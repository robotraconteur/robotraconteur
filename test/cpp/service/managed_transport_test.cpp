// Tests for ManagedTransport against the in-process test broker

#include <boost/shared_array.hpp>
#include <gtest/gtest.h>
#include <RobotRaconteur.h>
#include <RobotRaconteur/ManagedTransport.h>
#include <RobotRaconteur/RobotRaconteurServiceIndex.h>
#include <RobotRaconteur/RobotRaconteurServiceIndex_stubskel.h>
#include <boost/filesystem.hpp>

#include "com__robotraconteur__testing__TestService1.h"
#include "com__robotraconteur__testing__TestService1_stubskel.h"

#include "ServiceTestClient.h"
#include "ServiceTestClient2.h"
#include "ServiceTest.h"
#include "robotraconteur_generated.h"
#include "service_test_utils.h"
#include <boost/version.hpp>

// The test broker needs Boost.Asio 1.66 or later (bind_executor and executor-based strands)
#if BOOST_VERSION >= 106600
#include "managed_test_broker.h"
#endif

#include <chrono>
#include <future>
#include <cstdlib>
#include <thread>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>

using namespace RobotRaconteur;

#if BOOST_VERSION >= 106600

using namespace RobotRaconteur::test;
using namespace RobotRaconteurTest;

namespace
{

std::string MakeTempDir()
{
    char dir_template[] = "/tmp/rrmt-XXXXXX";
    char* d = mkdtemp(dir_template);
    if (!d)
        throw std::runtime_error("mkdtemp failed");
    return std::string(d);
}

bool WaitFor(const std::function<bool()>& pred, int timeout_ms = 5000)
{
    auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < end)
    {
        if (pred())
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return pred();
}

bool FileExists(const std::string& p)
{
    struct stat st;
    return stat(p.c_str(), &st) == 0;
}

RR_SHARED_PTR<RobotRaconteurNode> NewNode()
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    node->SetLogLevelFromEnvVariable();
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    for (auto& f : types)
        node->RegisterServiceType(f);
    return node;
}

// A broker running on its own node
struct BrokerFixture
{
    RR_SHARED_PTR<RobotRaconteurNode> node;
    std::shared_ptr<TestBroker> broker;
    std::string dir;

    BrokerFixture(const TestBrokerPolicy& policy = TestBrokerPolicy(), std::string dir_ = "")
    {
        dir = dir_.empty() ? MakeTempDir() : dir_;
        node = RR_MAKE_SHARED<RobotRaconteurNode>();
        node->Init();
        node->SetLogLevelFromEnvVariable();
        broker = std::make_shared<TestBroker>(node, dir, policy);
        broker->Start();
    }

    ~BrokerFixture()
    {
        broker->Close();
        node->Shutdown();
    }
};

// A node serving the test services through a ManagedTransport only
struct ManagedServer
{
    RR_SHARED_PTR<RobotRaconteurNode> node;
    RR_SHARED_PTR<ManagedTransport> transport;
    RR_SHARED_PTR<TcpTransport> unused_tcp;
    RobotRaconteurTestServiceSupport s;

    ManagedServer(const std::string& broker_path, const std::string& scheme, const std::string& nodename,
                  std::map<std::string, std::string> options = std::map<std::string, std::string>())
    {
        node = NewNode();
        options["role"] = "server";
        if (!nodename.empty())
            options["nodename"] = nodename;
        transport = RR_MAKE_SHARED<ManagedTransport>(node, broker_path, std::vector<std::string>{scheme}, options);
        node->RegisterTransport(transport);
        transport->Start();
        // The test service needs a TcpTransport object for func3; it is never started
        unused_tcp = RR_MAKE_SHARED<TcpTransport>(node);
        s.RegisterServices(unused_tcp, node);
    }

    ~ManagedServer() { node->Shutdown(); }
};

struct ManagedClient
{
    RR_SHARED_PTR<RobotRaconteurNode> node;
    std::vector<RR_SHARED_PTR<ManagedTransport> > transports;

    ManagedClient() { node = NewNode(); }

    RR_SHARED_PTR<ManagedTransport> Attach(
        const std::string& broker_path, const std::string& scheme,
        std::map<std::string, std::string> options = std::map<std::string, std::string>())
    {
        options["role"] = "client";
        RR_SHARED_PTR<ManagedTransport> t =
            RR_MAKE_SHARED<ManagedTransport>(node, broker_path, std::vector<std::string>{scheme}, options);
        node->RegisterTransport(t);
        t->Start();
        transports.push_back(t);
        return t;
    }

    RR_SHARED_PTR<testroot> Connect(const std::string& url) { return rr_cast<testroot>(node->ConnectService(url)); }

    ~ManagedClient() { node->Shutdown(); }
};

uint16_t RawPreface(const std::string& path, const std::vector<uint8_t>& ticket, std::string* connect_error = nullptr)
{
    boost::asio::io_context io;
    boost::asio::local::stream_protocol::socket s(io);
    boost::system::error_code ec;
    s.connect(boost::asio::local::stream_protocol::endpoint(path), ec);
    if (ec)
    {
        if (connect_error)
            *connect_error = ec.message();
        return 0xFFFF;
    }
    std::vector<uint8_t> p = mtu::EncodePreface(ticket);
    boost::asio::write(s, boost::asio::buffer(p), ec);
    if (ec)
        return 0xFFFE;
    uint8_t reply[8];
    boost::asio::read(s, boost::asio::buffer(reply), ec);
    if (ec)
        return 0xFFFD;
    return static_cast<uint16_t>(reply[6] | (reply[7] << 8));
}

std::vector<uint8_t> Ticket(const std::string& hex)
{
    std::vector<uint8_t> t;
    mtu::DecodeTicket(hex, t);
    return t;
}

// True if the peer closes fd within timeout_ms. Uses poll() rather than SO_RCVTIMEO, because macOS
// refuses setsockopt() on a socket whose peer has already closed it.
bool ReadsToEof(int fd, int timeout_ms = 3000)
{
    typedef std::chrono::steady_clock steady;
    steady::time_point deadline = steady::now() + std::chrono::milliseconds(timeout_ms);
    uint8_t buf[256];
    while (true)
    {
        int64_t left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - steady::now()).count();
        if (left <= 0)
            return false;
        pollfd p = {};
        p.fd = fd;
        p.events = POLLIN;
        int pr = ::poll(&p, 1, static_cast<int>(left));
        if (pr < 0 && errno == EINTR)
            continue;
        if (pr <= 0)
            return false;
        ssize_t r = ::recv(fd, buf, sizeof(buf), MSG_DONTWAIT);
        if (r == 0)
            return true;
        if (r < 0 && errno == ECONNRESET)
            return true;
        if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
            return false;
    }
}
} // namespace

TEST(ManagedTransport, ParseEnvironment)
{
    std::vector<std::map<std::string, std::string> > e = ManagedTransport::ParseBrokersEnvironment(
        "rr+svc@/run/sup.sock#tok1; rr+workers,rr+jobs@fd:3 ;rr+mesh@/run/a#b/broker.sock#t2");
    ASSERT_EQ(e.size(), 3u);
    EXPECT_EQ(e[0]["schemes"], "rr+svc");
    EXPECT_EQ(e[0]["address"], "/run/sup.sock");
    EXPECT_EQ(e[0]["token"], "tok1");
    EXPECT_EQ(e[1]["schemes"], "rr+workers,rr+jobs");
    EXPECT_EQ(e[1]["fd"], "3");
    EXPECT_EQ(e[1].count("token"), 0u);
    EXPECT_EQ(e[2]["address"], "/run/a#b/broker.sock");
    EXPECT_EQ(e[2]["token"], "t2");

    EXPECT_TRUE(ManagedTransport::ParseBrokersEnvironment("").empty());
    EXPECT_THROW(ManagedTransport::ParseBrokersEnvironment("noschemes"), InvalidArgumentException);
    EXPECT_THROW(ManagedTransport::ParseBrokersEnvironment("rr+x@fd:abc"), InvalidArgumentException);
    EXPECT_THROW(ManagedTransport::ParseBrokersEnvironment("RR X@/p"), InvalidArgumentException);
    // The token of an invalid entry is left out of the error message
    const char* bad_entries[] = {"noschemes#secrettoken", "rr+x@fd:abc#secrettoken", "rr+x@#secrettoken"};
    for (size_t i = 0; i < 3; i++)
    {
        try
        {
            ManagedTransport::ParseBrokersEnvironment(bad_entries[i]);
            ADD_FAILURE() << bad_entries[i] << " was accepted";
        }
        catch (InvalidArgumentException& exp)
        {
            EXPECT_EQ(std::string::npos, std::string(exp.what()).find("secrettoken")) << exp.what();
        }
    }
    // A scheme may appear only once
    EXPECT_THROW(ManagedTransport::ParseBrokersEnvironment("rr+a@/x;rr+b,rr+a@/y"), InvalidArgumentException);
    EXPECT_THROW(ManagedTransport::ParseBrokersEnvironment("rr+a,rr+a@/x"), InvalidArgumentException);
}

TEST(ManagedTransport, NodeNameOption)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    std::vector<std::string> schemes = {"rr+workers"};
    auto create = [&](const std::string& name) {
        ManagedTransport t(n, "/tmp/unused.sock", schemes, {{"nodename", name}});
    };
    EXPECT_NO_THROW(create("com.example.worker-1"));
    EXPECT_NO_THROW(create(std::string(1024, 'a')));
    EXPECT_THROW(create(std::string(1025, 'a')), InvalidArgumentException);
    EXPECT_THROW(create(""), InvalidArgumentException);
    EXPECT_THROW(create("1abc"), InvalidArgumentException);
    EXPECT_THROW(create("a b"), InvalidArgumentException);
    EXPECT_THROW(create("a\n"), InvalidArgumentException);
    n->Shutdown();
}

TEST(ManagedTransport, ConnectInBackground)
{
    std::string dir = MakeTempDir();
    std::string path = dir + "/broker.sock";
    std::map<std::string, std::string> wait = {{"connect_in_background", "true"}, {"reconnect_period", "200"}};

    // The broker isn't there yet
    auto start = std::chrono::steady_clock::now();
    std::unique_ptr<ManagedServer> server(new ManagedServer(path, "rr+workers", "managed_server", wait));
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(path, "rr+workers", wait);
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::milliseconds(1000));
    EXPECT_FALSE(ct->IsBrokerConnected());
    EXPECT_FALSE(server->transport->IsBrokerConnected());
    EXPECT_THROW(client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService"),
                 ConnectionException);
    // Start() again does nothing more
    ct->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    BrokerFixture b(TestBrokerPolicy(), dir);
    EXPECT_TRUE(WaitFor([&] { return ct->IsBrokerConnected() && server->transport->IsBrokerConnected(); }));
    EXPECT_EQ(b.broker->MemberCount(), 2u);
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    ct->Start();
    EXPECT_EQ(b.broker->MemberCount(), 2u);

    // Invalid combinations
    std::map<std::string, std::string> no_period = {{"connect_in_background", "true"}, {"reconnect_period", "0"}};
    EXPECT_THROW(ManagedTransport(client.node, path, std::vector<std::string>{"rr+other"}, no_period),
                 InvalidArgumentException);
    int fds[2];
    ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
    EXPECT_THROW(
        ManagedTransport(client.node, static_cast<int64_t>(fds[0]), std::vector<std::string>{"rr+other"}, wait),
        InvalidArgumentException);
    ::close(fds[0]);
    ::close(fds[1]);
}

TEST(ManagedTransport, ReconnectContinuesAfterFailedStart)
{
    // The broker is lost, and Start() is called while a reconnect attempt is in its handshake. When that
    // attempt fails, Start() reports the failure, and the transport must keep trying to reconnect.
    std::string dir = MakeTempDir();
    std::string path = dir + "/broker.sock";
    std::map<std::string, std::string> fast = {{"reconnect_period", "200"}};
    std::unique_ptr<BrokerFixture> b(new BrokerFixture(TestBrokerPolicy(), dir));
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(path, "rr+workers", fast);
    ASSERT_TRUE(ct->IsBrokerConnected());
    b.reset();
    EXPECT_TRUE(WaitFor([&] { return !ct->IsBrokerConnected(); }));

    {
        // A broker that accepts but never answers the handshake
        boost::asio::io_context io;
        boost::asio::local::stream_protocol::acceptor acceptor(io,
                                                               boost::asio::local::stream_protocol::endpoint(path));
        boost::asio::local::stream_protocol::socket peer(io);
        acceptor.accept(peer);

        std::promise<std::string> started;
        ct->AsyncStart([&started](const RR_SHARED_PTR<RobotRaconteurException>& err) {
            started.set_value(err ? err->what() : "");
        });
        boost::system::error_code ec;
        acceptor.close(ec);
        ::unlink(path.c_str());
        peer.close(ec);

        std::future<std::string> f = started.get_future();
        ASSERT_EQ(f.wait_for(std::chrono::seconds(5)), std::future_status::ready);
        EXPECT_NE(f.get(), "");
    }

    BrokerFixture b2(TestBrokerPolicy(), dir);
    EXPECT_TRUE(WaitFor([&] { return ct->IsBrokerConnected(); })) << "the transport stopped reconnecting";
}

TEST(ManagedTransport, CapabilityNegotiation)
{
    std::vector<uint32_t> caps;
    caps.push_back(mtu::CAPABILITY_CONTROL_PAGE | 0x1);
    caps.push_back(mtu::CAPABILITY_MEMBER_PAGE | mtu::CAPABILITY_MEMBER_CAN_LISTEN);
    caps.push_back(mtu::CAPABILITY_CONTROL_PAGE | 0x4);
    caps.push_back(0x02000000 | 0x1); // a CreateConnection page is not confused with ours
    EXPECT_EQ(mtu::GetCapabilityPage(caps, mtu::CAPABILITY_CONTROL_PAGE), 0x5u);
    EXPECT_EQ(mtu::GetCapabilityPage(caps, mtu::CAPABILITY_MEMBER_PAGE), mtu::CAPABILITY_MEMBER_CAN_LISTEN);
    EXPECT_EQ(mtu::GetCapabilityPage(caps, 0x10200000), 0u);

    EXPECT_EQ(mtu::SelectHighestVersion(0x5), 0x4u);
    EXPECT_EQ(mtu::SelectHighestVersion(0x5 & mtu::SUPPORTED_CONTROL_VERSIONS), mtu::CAPABILITY_CONTROL_V1);
    EXPECT_EQ(mtu::SelectHighestVersion(0), 0u);

    EXPECT_TRUE(mtu::IsSingleBit(0x1));
    EXPECT_TRUE(mtu::IsSingleBit(0x80000));
    EXPECT_FALSE(mtu::IsSingleBit(0));
    EXPECT_FALSE(mtu::IsSingleBit(0x3));

    // V1 preface bytes are unchanged by the version mask
    std::vector<uint8_t> p = mtu::EncodePreface(std::vector<uint8_t>(16, 1));
    EXPECT_EQ(p[4], 1);
    EXPECT_EQ(p[5], 0);
    std::vector<uint8_t> r = mtu::EncodePrefaceReply(mtu::PrefaceStatus_OK);
    EXPECT_EQ(r[4] | (r[5] << 8), mtu::PREFACE_V1);
}

TEST(ManagedTransport, PrefaceAbortsOnNodeShutdown)
{
    // A preface waiting on a silent peer must not hold its socket open past node shutdown
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    boost::asio::io_context io;
    std::vector<RR_SHARED_PTR<boost::asio::local::stream_protocol::socket> > peers;
    for (int i = 0; i < 2; i++)
    {
        int fds[2];
        ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
        RR_SHARED_PTR<RobotRaconteur::detail::ManagedSocket> s =
            RR_MAKE_SHARED<RobotRaconteur::detail::ManagedSocket>(n);
        s->Assign(fds[0]);
        RR_SHARED_PTR<boost::asio::local::stream_protocol::socket> peer(
            new boost::asio::local::stream_protocol::socket(io));
        peer->assign(boost::asio::local::stream_protocol(), fds[1]);
        if (i == 0)
        {
            // Dial side, waiting for the reply
            mtu::AsyncClientPreface(n, s, std::vector<uint8_t>(16, 1), 60000,
                                    [](const RR_SHARED_PTR<RobotRaconteurException>&) {});
        }
        else
        {
            // Accept side, waiting for the preface
            mtu::AsyncServerReadPreface(
                n, s, 60000,
                [](const std::vector<uint8_t>&, uint16_t, const RR_SHARED_PTR<RobotRaconteurException>&) {});
        }
        peers.push_back(peer);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    n->Shutdown();

    // Each peer reads to end of file well before the 60 s preface timeout
    for (size_t i = 0; i < peers.size(); i++)
    {
        EXPECT_TRUE(ReadsToEof(peers[i]->native_handle(), 5000)) << "preface socket " << i << " still open";
    }
}

TEST(ManagedTransport, CloseAbortsBrokerHandshake)
{
    // A broker that accepts but never answers the handshake. Close() must close the member's
    // socket at once instead of leaving the handshake to time out.
    std::string dir = MakeTempDir();
    std::string path = dir + "/silent.sock";
    boost::asio::io_context io;
    boost::asio::local::stream_protocol::acceptor acceptor(io, boost::asio::local::stream_protocol::endpoint(path));

    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    std::vector<std::string> schemes(1, "rr+silent");
    RR_SHARED_PTR<ManagedTransport> t =
        RR_MAKE_SHARED<ManagedTransport>(n, path, schemes, std::map<std::string, std::string>());
    n->RegisterTransport(t);
    std::promise<std::string> started;
    t->AsyncStart(
        [&started](const RR_SHARED_PTR<RobotRaconteurException>& err) { started.set_value(err ? err->what() : ""); });

    boost::asio::local::stream_protocol::socket peer(io);
    acceptor.accept(peer);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    t->Close();

    std::future<std::string> f = started.get_future();
    ASSERT_EQ(f.wait_for(std::chrono::seconds(3)), std::future_status::ready);
    EXPECT_NE(f.get(), "");
    EXPECT_TRUE(ReadsToEof(peer.native_handle())) << "member kept the broker socket open after Close()";
    n->Shutdown();
}

TEST(ManagedTransport, CloseAbortsOutgoingConnection)
{
    // The client reaches a listener that accepts the preface and then never answers the Robot
    // Raconteur CreateConnection. Closing the transport fails the connect at once and closes the
    // connection's socket.
    std::string dir = MakeTempDir();
    TestBrokerPolicy policy;
    policy.force_mode = "direct";
    policy.direct_address_override = dir + "/silent-target.sock";
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");

    boost::asio::io_context io;
    boost::asio::local::stream_protocol::acceptor acceptor(
        io, boost::asio::local::stream_protocol::endpoint(policy.direct_address_override));

    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");
    RR_SHARED_PTR<RobotRaconteurNode> cn = client.node;
    std::future<void> connect = std::async(std::launch::async, [cn]() {
        cn->ConnectService("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    });

    boost::asio::local::stream_protocol::socket peer(io);
    acceptor.accept(peer);
    uint8_t header[8];
    boost::asio::read(peer, boost::asio::buffer(header));
    std::vector<uint8_t> ticket(header[6] | (header[7] << 8));
    boost::asio::read(peer, boost::asio::buffer(ticket));
    std::vector<uint8_t> reply = mtu::EncodePrefaceReply(mtu::PrefaceStatus_OK);
    boost::asio::write(peer, boost::asio::buffer(reply));
    // The client now waits for the CreateConnection answer
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    ct->Close();

    ASSERT_EQ(connect.wait_for(std::chrono::seconds(3)), std::future_status::ready);
    EXPECT_ANY_THROW(connect.get());
    EXPECT_TRUE(ReadsToEof(peer.native_handle())) << "connection socket still open after Close()";
}

TEST(ManagedTransport, SocketReadsWholeBuffer)
{
    // AsyncRead assembles a buffer from several small writes
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    int fds[2];
    ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
    RR_SHARED_PTR<RobotRaconteur::detail::ManagedSocket> s = RR_MAKE_SHARED<RobotRaconteur::detail::ManagedSocket>(n);
    s->Assign(fds[0]);

    std::vector<uint8_t> buf(1000);
    std::promise<std::pair<boost::system::error_code, size_t> > done;
    ASSERT_TRUE(s->AsyncRead(&buf[0], buf.size(), [&done](const boost::system::error_code& ec, size_t len) {
        done.set_value(std::make_pair(ec, len));
    }));
    std::vector<uint8_t> src(1000);
    for (size_t i = 0; i < src.size(); i++)
        src[i] = static_cast<uint8_t>(i * 7);
    for (size_t i = 0; i < src.size(); i += 100)
    {
        ASSERT_EQ(::write(fds[1], &src[i], 100), 100);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::future<std::pair<boost::system::error_code, size_t> > f = done.get_future();
    ASSERT_EQ(f.wait_for(std::chrono::seconds(3)), std::future_status::ready);
    std::pair<boost::system::error_code, size_t> r = f.get();
    EXPECT_FALSE(r.first) << r.first.message();
    EXPECT_EQ(r.second, src.size());
    EXPECT_EQ(buf, src);

    // A write back of the whole buffer arrives intact
    std::promise<boost::system::error_code> wrote;
    ASSERT_TRUE(s->AsyncWrite(&src[0], src.size(),
                              [&wrote](const boost::system::error_code& ec, size_t) { wrote.set_value(ec); }));
    std::vector<uint8_t> back(src.size());
    size_t got = 0;
    while (got < back.size())
    {
        ssize_t r2 = ::read(fds[1], &back[got], back.size() - got);
        ASSERT_GT(r2, 0);
        got += static_cast<size_t>(r2);
    }
    EXPECT_EQ(back, src);
    EXPECT_FALSE(wrote.get_future().get());

    EXPECT_TRUE(s->Close());
    EXPECT_FALSE(s->Close());
    ::close(fds[1]);
    n->Shutdown();
}

TEST(ManagedTransport, SchemeRegistry)
{
    RR_SHARED_PTR<RobotRaconteurNode> n1 = NewNode();
    RR_SHARED_PTR<RobotRaconteurNode> n2 = NewNode();
    std::vector<std::string> s1 = {"rr+a", "rr+b"};

    EXPECT_THROW(ManagedTransport(n1, "/tmp/x.sock", std::vector<std::string>{"rr+local"}), InvalidArgumentException);
    EXPECT_THROW(ManagedTransport(n1, "/tmp/x.sock", std::vector<std::string>{"Bad Scheme"}), InvalidArgumentException);
    std::map<std::string, std::string> bad_opt = {{"bogus", "1"}};
    EXPECT_THROW(ManagedTransport(n1, "/tmp/x.sock", s1, bad_opt), InvalidArgumentException);

    RR_SHARED_PTR<ManagedTransport> t1 = RR_MAKE_SHARED<ManagedTransport>(n1, "/tmp/x.sock", s1);
    // Overlap on the same node is refused
    EXPECT_THROW(RR_MAKE_SHARED<ManagedTransport>(n1, "/tmp/y.sock", std::vector<std::string>{"rr+b", "rr+c"}),
                 InvalidArgumentException);
    // Disjoint schemes on the same node are allowed
    RR_SHARED_PTR<ManagedTransport> t2 =
        RR_MAKE_SHARED<ManagedTransport>(n1, "/tmp/y.sock", std::vector<std::string>{"rr+c"});
    // The same scheme on another node is allowed
    RR_SHARED_PTR<ManagedTransport> t3 = RR_MAKE_SHARED<ManagedTransport>(n2, "/tmp/x.sock", s1);

    EXPECT_TRUE(t1->CanConnectService("rr+a:///?nodename=x&service=y"));
    EXPECT_TRUE(t1->CanConnectService("rr+b:///?nodename=x&service=y"));
    EXPECT_FALSE(t1->CanConnectService("rr+c:///?nodename=x&service=y"));
    EXPECT_FALSE(t1->CanConnectService("rr+ab:///?nodename=x&service=y"));

    // After Close the schemes can be reused, and the closed instance stops claiming them
    t1->Close();
    EXPECT_FALSE(t1->CanConnectService("rr+a:///?nodename=x&service=y"));
    RR_SHARED_PTR<ManagedTransport> t4 = RR_MAKE_SHARED<ManagedTransport>(n1, "/tmp/z.sock", s1);

    // Not connected: Start fails and connections are refused
    n1->RegisterTransport(t4);
    EXPECT_THROW(t4->Start(), ConnectionException);
    EXPECT_FALSE(t4->IsBrokerConnected());

    n1->Shutdown();
    n2->Shutdown();
}

TEST(ManagedTransport, FullTestDirect)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");

    RR_SHARED_PTR<RobotRaconteurNode> cnode = RobotRaconteurNode::sp();
    cnode->SetLogLevelFromEnvVariable();
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    for (auto& f : types)
    {
        if (!cnode->IsServiceTypeRegistered(f->GetServiceName()))
            cnode->RegisterServiceType(f);
    }
    std::map<std::string, std::string> opts = {{"role", "client"}};
    RR_SHARED_PTR<ManagedTransport> ct =
        RR_MAKE_SHARED<ManagedTransport>(cnode, b.broker->control_path, std::vector<std::string>{"rr+workers"}, opts);
    cnode->RegisterTransport(ct);
    ct->Start();
    ASSERT_TRUE(ct->IsBrokerConnected());

    {
        ServiceTestClient cl;
        EXPECT_NO_THROW(
            cl.RunFullTest("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService",
                           "rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService_auth"));
    }

    // In direct mode the broker never carries data bytes
    EXPECT_EQ(b.broker->data_bytes.load(), 0u);

    RR_SHARED_PTR<RRObject> obj =
        cnode->ConnectService("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    std::map<std::string, std::string> attrs = ct->GetConnectionAttributes(obj);
    EXPECT_EQ(attrs["mode"], "direct");
    EXPECT_EQ(attrs["scheme"], "rr+workers");
    EXPECT_EQ(attrs["verified"], "true");
    EXPECT_EQ(attrs["peer_nodename"], "managed_server");
    EXPECT_TRUE(ct->IsSecurePeerIdentityVerified(obj));
    EXPECT_EQ(ct->GetSecurePeerIdentity(obj), server.node->NodeID().ToString());
    cnode->DisconnectService(obj);

    // The listener directory is empty once connections are set up
    EXPECT_TRUE(boost::filesystem::is_empty(b.broker->listen_dir));

    ct->Close();
}

TEST(ManagedTransport, RelayMode)
{
    TestBrokerPolicy policy;
    policy.force_mode = "relay";
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");

    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj->func3(1.0, 2.5), 3.5);
    uint64_t before = b.broker->data_bytes.load();
    size_t payload = 0;
    for (int i = 0; i < 50; i++)
    {
        payload += obj->get_d2()->size() * sizeof(double);
    }
    // Every byte goes through the broker in proxied mode
    EXPECT_GT(payload, 0u);
    EXPECT_GE(b.broker->data_bytes.load() - before, payload);
    EXPECT_EQ(ct->GetConnectionAttributes(obj)["mode"], "relay");
    EXPECT_TRUE(ct->IsSecurePeerIdentityVerified(obj));
}

TEST(ManagedTransport, CannotListenUsesRelayMode)
{
    BrokerFixture b;
    std::map<std::string, std::string> sopts = {{"can_listen", "false"}};
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server", sopts);
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj->func3(2.0, 2.0), 4.0);
    EXPECT_EQ(ct->GetConnectionAttributes(obj)["mode"], "relay");
    EXPECT_GT(b.broker->data_bytes.load(), 0u);
}

TEST(ManagedTransport, DiscoveryPrivacyAndServices)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    client.Attach(b.broker->control_path, "rr+workers");

    // The client also has a LocalTransport. The managed server must not appear in rr+local discovery.
    RR_SHARED_PTR<LocalTransport> lt = RR_MAKE_SHARED<LocalTransport>(client.node);
    client.node->RegisterTransport(lt);

    std::vector<ServiceInfo2> found = client.node->FindServiceByType("com.robotraconteur.testing.TestService1.testroot",
                                                                     std::vector<std::string>{"rr+workers"});
    bool found_service = false;
    for (auto& s : found)
    {
        if (s.Name == "RobotRaconteurTestService")
        {
            found_service = true;
            EXPECT_EQ(s.NodeID, server.node->NodeID());
            ASSERT_FALSE(s.ConnectionURL.empty());
            EXPECT_TRUE(boost::starts_with(s.ConnectionURL.at(0), "rr+workers://"));
        }
    }
    EXPECT_TRUE(found_service);

    std::vector<NodeInfo2> by_name =
        client.node->FindNodeByName("managed_server", std::vector<std::string>{"rr+workers"});
    ASSERT_EQ(by_name.size(), 1u);
    EXPECT_EQ(by_name[0].NodeID, server.node->NodeID());

    std::vector<NodeInfo2> local =
        client.node->FindNodeByID(server.node->NodeID(), std::vector<std::string>{"rr+local", "rr+tcp"});
    EXPECT_TRUE(local.empty());
    EXPECT_TRUE(server.transport->GetServerListenUrls().size() == 1);
    EXPECT_TRUE(boost::starts_with(server.transport->GetServerListenUrls().at(0), "rr+workers:///?nodeid="));

    // The broker pulls the member's service index
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("managed_server");
    ASSERT_TRUE(m);
    RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "GetLocalNodeServices");
    RR_INTRUSIVE_PTR<MessageEntry> ret = m->Request(req);
    RR_INTRUSIVE_PTR<RRMap<int32_t, RobotRaconteurServiceIndex::ServiceInfo> > services =
        b.node->UnpackMapType<int32_t, RobotRaconteurServiceIndex::ServiceInfo>(
            ret->FindElement("services")->CastDataToNestedList());
    bool has_service = false;
    for (auto& e : *services)
    {
        if (e.second->Name == "RobotRaconteurTestService")
        {
            has_service = true;
            std::string url = RRArrayToString(e.second->ConnectionURL->at(1));
            EXPECT_TRUE(boost::starts_with(url, "rr+workers:///?nodeid=")) << url;
        }
    }
    EXPECT_TRUE(has_service);

    // Registering a service notifies the broker
    int before = b.broker->services_changed_count.load();
    RobotRaconteurTestServiceSupport s2;
    RR_SHARED_PTR<RobotRaconteurTest_testroot> extra = RR_MAKE_SHARED<RobotRaconteurTest_testroot>(server.unused_tcp);
    server.node->RegisterService("ExtraService", "com.robotraconteur.testing.TestService1", extra);
    EXPECT_TRUE(WaitFor([&] { return b.broker->services_changed_count.load() > before; }));
}

TEST(ManagedTransport, MultipleBrokers)
{
    BrokerFixture ba;
    BrokerFixture bb;
    ManagedServer sa(ba.broker->control_path, "rr+a", "server_a");
    ManagedServer sb(bb.broker->control_path, "rr+b", "server_b");

    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ta = client.Attach(ba.broker->control_path, "rr+a");
    RR_SHARED_PTR<ManagedTransport> tb = client.Attach(bb.broker->control_path, "rr+b");

    RR_SHARED_PTR<testroot> oa = client.Connect("rr+a:///?nodename=server_a&service=RobotRaconteurTestService");
    RR_SHARED_PTR<testroot> ob = client.Connect("rr+b:///?nodename=server_b&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(oa->func3(1, 1), 2);
    EXPECT_DOUBLE_EQ(ob->func3(2, 2), 4);

    // Each scheme resolves only through its own broker
    EXPECT_THROW(client.Connect("rr+a:///?nodename=server_b&service=RobotRaconteurTestService"),
                 RobotRaconteurException);

    std::vector<NodeInfo2> na = client.node->FindNodeByName("server_a", std::vector<std::string>{"rr+a"});
    std::vector<NodeInfo2> nb_on_a = client.node->FindNodeByName("server_b", std::vector<std::string>{"rr+a"});
    std::vector<NodeInfo2> nb = client.node->FindNodeByName("server_b", std::vector<std::string>{"rr+b"});
    EXPECT_EQ(na.size(), 1u);
    EXPECT_TRUE(nb_on_a.empty());
    EXPECT_EQ(nb.size(), 1u);

    // Losing broker A does not affect broker B
    ba.broker->Close();
    EXPECT_TRUE(WaitFor([&] { return !ta->IsBrokerConnected(); }));
    EXPECT_TRUE(tb->IsBrokerConnected());
    EXPECT_DOUBLE_EQ(ob->func3(3, 3), 6);
    RR_SHARED_PTR<testroot> ob2 = client.Connect("rr+b:///?nodename=server_b&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(ob2->func3(1, 3), 4);
}

TEST(ManagedTransport, DirectTickets)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("managed_server");
    ASSERT_TRUE(m);

    // Wrong ticket: refused, listener unlinked, second attempt refused
    std::string ticket = mtu::NewTicket(b.broker->node.get());
    std::string addr = b.broker->SendIncomingDirect(m, ticket);
    ASSERT_FALSE(addr.empty());
    EXPECT_TRUE(boost::starts_with(addr, b.broker->listen_dir + "/"));
    EXPECT_TRUE(FileExists(addr));
    struct stat st;
    ASSERT_EQ(stat(addr.c_str(), &st), 0);
    EXPECT_EQ(st.st_mode & 0077, 0u);
    EXPECT_EQ(RawPreface(addr, Ticket(mtu::NewTicket(b.broker->node.get()))), mtu::PrefaceStatus_BadTicket);
    EXPECT_FALSE(FileExists(addr));
    std::string err;
    EXPECT_EQ(RawPreface(addr, Ticket(ticket), &err), 0xFFFF);

    // Correct ticket: accepted, listener unlinked, replay refused
    std::string ticket2 = mtu::NewTicket(b.broker->node.get());
    std::string addr2 = b.broker->SendIncomingDirect(m, ticket2);
    EXPECT_EQ(RawPreface(addr2, Ticket(ticket2)), mtu::PrefaceStatus_OK);
    EXPECT_FALSE(FileExists(addr2));
    EXPECT_EQ(RawPreface(addr2, Ticket(ticket2)), 0xFFFF);

    // Wrong version: refused
    std::string ticket3 = mtu::NewTicket(b.broker->node.get());
    std::string addr3 = b.broker->SendIncomingDirect(m, ticket3);
    {
        boost::asio::io_context io;
        boost::asio::local::stream_protocol::socket s(io);
        s.connect(boost::asio::local::stream_protocol::endpoint(addr3));
        std::vector<uint8_t> p = mtu::EncodePreface(Ticket(ticket3));
        // Offer only an unknown version bit
        p[4] = 0x08;
        p[5] = 0;
        boost::asio::write(s, boost::asio::buffer(p));
        uint8_t reply[8];
        boost::asio::read(s, boost::asio::buffer(reply));
        EXPECT_EQ(reply[6] | (reply[7] << 8), mtu::PrefaceStatus_UnsupportedVersion);
        // The reply carries the acceptor's supported versions
        EXPECT_EQ(reply[4] | (reply[5] << 8), mtu::SUPPORTED_PREFACE_VERSIONS);
    }

    // Nobody connects: the listener is removed after the 10 s timeout
    std::string addr4 = b.broker->SendIncomingDirect(m, mtu::NewTicket(b.broker->node.get()));
    EXPECT_TRUE(FileExists(addr4));
    EXPECT_TRUE(WaitFor([&] { return !FileExists(addr4); }, 15000));
}

TEST(ManagedTransport, FallbackWhenNoListener)
{
    TestBrokerPolicy policy;
    policy.bogus_direct_address = true;
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");

    auto start = std::chrono::steady_clock::now();
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    EXPECT_EQ(ct->GetConnectionAttributes(obj)["mode"], "relay");
    // Retries are capped at about 2 s before the fallback
    EXPECT_LT(elapsed.count(), 5000);
    EXPECT_GT(elapsed.count(), 1000);
}

// An error other than "listener not there" falls back without retries
TEST(ManagedTransport, FallbackWhenListenerUnreachable)
{
    BrokerFixture b;
    // ENOTDIR: the parent is a socket, not a directory
    b.broker->policy.direct_address_override = b.broker->control_path + "/x.sock";
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");

    auto start = std::chrono::steady_clock::now();
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    EXPECT_EQ(ct->GetConnectionAttributes(obj)["mode"], "relay");
    EXPECT_LT(elapsed.count(), 1000);
}

// A connection response that arrives after its request timed out releases the stream
TEST(ManagedTransport, LateConnectionResponseReportsClosed)
{
    BrokerFixture b;
    ManagedClient client;
    client.Attach(b.broker->control_path, "rr+workers");
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMemberByID(client.node->NodeID());
    ASSERT_TRUE(m);
    {
        std::lock_guard<std::mutex> l(b.broker->lock);
        TestBroker::ConnRecord r;
        r.a = m;
        r.a_id = client.node->NodeID();
        r.direct = true;
        r.b_closed = true;
        b.broker->connections[77] = r;
    }
    RR_INTRUSIVE_PTR<MessageEntry> res =
        CreateMessageEntry(MessageEntryType_FunctionCallRes, "RequestTransportConnection");
    res->ServicePath = mtu::CONTROL_SERVICE_PATH;
    res->RequestID = 1000000;
    mtu::AddString(res, "mode", "direct");
    mtu::AddUInt64(res, "connection_id", 77);
    m->Send(res);
    EXPECT_TRUE(WaitFor([&] { return b.broker->ConnectionCount() == 0; }));
}

TEST(ManagedTransport, Security)
{
    TestBrokerPolicy policy;
    policy.token = "secret";
    policy.attrs = {{"principal", "alice"}, {"app_id", "app1"}};
    BrokerFixture b(policy);

    // Wrong or missing token is refused
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        std::map<std::string, std::string> opts = {{"token", "wrong"}};
        RR_SHARED_PTR<ManagedTransport> t =
            RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, std::vector<std::string>{"rr+workers"}, opts);
        n->RegisterTransport(t);
        EXPECT_THROW(t->Start(), AuthenticationException);
        EXPECT_FALSE(t->IsBrokerConnected());
        n->Shutdown();
    }
    EXPECT_GE(b.broker->rejected_count.load(), 1);

    std::map<std::string, std::string> tok = {{"token", "secret"}};
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server", tok);

    // A service that requires a verified client accepts the broker-attested client
    std::string authdata = "verifieduser 0b91dec4fe98266a03b136b59219d0d6 objectlock";
    RR_SHARED_PTR<PasswordFileUserAuthenticator> auth = RR_MAKE_SHARED<PasswordFileUserAuthenticator>(authdata, true);
    std::map<std::string, std::string> policies = {{"requirevaliduser", "true"}};
    RR_SHARED_PTR<RobotRaconteurTest_testroot> vroot = RR_MAKE_SHARED<RobotRaconteurTest_testroot>(server.unused_tcp);
    server.node->RegisterService("VerifiedService", "com.robotraconteur.testing.TestService1", vroot,
                                 RR_MAKE_SHARED<ServiceSecurityPolicy>(auth, policies));

    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers", tok);
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred = AllocateEmptyRRMap<std::string, RRValue>();
    cred->insert(std::make_pair("password", stringToRRArray("testpass1")));
    RR_SHARED_PTR<testroot> vobj = rr_cast<testroot>(client.node->ConnectService(
        "rr+workers:///?nodename=managed_server&service=VerifiedService", "verifieduser", cred));
    EXPECT_DOUBLE_EQ(vobj->func3(1, 1), 2);

    std::map<std::string, std::string> attrs = ct->GetConnectionAttributes(vobj);
    EXPECT_EQ(attrs["attr.principal"], "alice");
    EXPECT_EQ(attrs["attr.app_id"], "app1");
    EXPECT_EQ(attrs["peer_nodeid"], server.node->NodeID().ToString());

    // The successful login above went through PasswordFileUserAuthenticator with require_verified_client,
    // so the server verified the client through the broker attestation (Security.cpp managed rule)
}

TEST(ManagedTransport, UnverifiedAttestationRefused)
{
    TestBrokerPolicy policy;
    policy.attest_verified = false;
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");

    std::string authdata = "verifieduser 0b91dec4fe98266a03b136b59219d0d6 objectlock";
    RR_SHARED_PTR<PasswordFileUserAuthenticator> auth = RR_MAKE_SHARED<PasswordFileUserAuthenticator>(authdata, true);
    std::map<std::string, std::string> policies = {{"requirevaliduser", "true"}};
    RR_SHARED_PTR<RobotRaconteurTest_testroot> vroot = RR_MAKE_SHARED<RobotRaconteurTest_testroot>(server.unused_tcp);
    server.node->RegisterService("VerifiedService", "com.robotraconteur.testing.TestService1", vroot,
                                 RR_MAKE_SHARED<ServiceSecurityPolicy>(auth, policies));

    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");

    // Without broker attestation the peer is not verified, on either side
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_FALSE(ct->IsSecurePeerIdentityVerified(obj));
    EXPECT_EQ(ct->GetConnectionAttributes(obj)["verified"], "false");
    EXPECT_THROW(ct->GetSecurePeerIdentity(obj), AuthenticationException);

    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred = AllocateEmptyRRMap<std::string, RRValue>();
    cred->insert(std::make_pair("password", stringToRRArray("testpass1")));
    EXPECT_THROW(client.node->ConnectService("rr+workers:///?nodename=managed_server&service=VerifiedService",
                                             "verifieduser", cred),
                 AuthenticationException);
}

namespace
{
// A client that speaks Robot Raconteur stream framing without a node, so it can claim any NodeID
struct RawStreamClient
{
    boost::asio::io_context io;
    boost::asio::local::stream_protocol::socket s;

    RawStreamClient(const std::string& path, const std::string& ticket) : s(io)
    {
        s.connect(boost::asio::local::stream_protocol::endpoint(path));
        std::vector<uint8_t> p = mtu::EncodePreface(Ticket(ticket));
        boost::asio::write(s, boost::asio::buffer(p));
        uint8_t reply[8];
        boost::asio::read(s, boost::asio::buffer(reply));
        EXPECT_EQ(reply[6] | (reply[7] << 8), mtu::PrefaceStatus_OK);
        timeval tv = {5, 0};
        setsockopt(s.native_handle(), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    }

    // Send a message with one entry. True if it was answered, false if the server closed the stream
    bool Request(const NodeID& sender, MessageEntryType type, const std::string& member,
                 const std::string& service_path = "")
    {
        RR_INTRUSIVE_PTR<Message> m = CreateMessage();
        m->header = CreateMessageHeader();
        m->header->SenderNodeID = sender;
        m->header->SenderEndpoint = 1234;
        RR_INTRUSIVE_PTR<MessageEntry> e = m->AddEntry(type, member);
        e->ServicePath = service_path;
        e->RequestID = 1;
        m->ComputeSize();
        std::vector<uint8_t> buf(m->header->MessageSize);
        ArrayBinaryWriter w(buf.data(), 0, buf.size());
        m->Write(w);
        boost::system::error_code ec;
        boost::asio::write(s, boost::asio::buffer(buf), ec);

        uint8_t head[8];
        if (!Read(head, 8))
            return false;
        uint32_t size = 0;
        std::memcpy(&size, head + 4, 4);
        std::vector<uint8_t> rest(size - 8);
        return Read(rest.data(), rest.size());
    }

  private:
    bool Read(uint8_t* p, size_t n)
    {
        while (n > 0)
        {
            ssize_t r = ::recv(s.native_handle(), p, n, 0);
            // A timeout means that the stream stayed open without an answer
            if (r < 0)
                EXPECT_TRUE(errno != EAGAIN && errno != EWOULDBLOCK);
            if (r <= 0)
                return false;
            p += r;
            n -= static_cast<size_t>(r);
        }
        return true;
    }
};
} // namespace

TEST(ManagedTransport, TargetChecksClientNodeID)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("managed_server");
    ASSERT_TRUE(m);
    const NodeID attested = NodeID::NewUniqueID();
    const NodeID other = NodeID::NewUniqueID();
    const std::string svc = "RobotRaconteurTestService";
    uint64_t id = 0x100000000ull + 5000;
    auto open = [&](const std::string& peer) {
        std::string ticket = mtu::NewTicket(b.broker->node.get());
        std::string addr = b.broker->SendIncomingDirect(m, ticket, ++id, peer);
        return std::make_shared<RawStreamClient>(addr, ticket);
    };

    // The attested client
    auto c = open(attested.ToString());
    EXPECT_TRUE(c->Request(attested, MessageEntryType_StreamOp, "CreateConnection"));
    EXPECT_TRUE(c->Request(attested, MessageEntryType_ConnectClient, "", svc));

    // CreateConnection with another NodeID, or none
    EXPECT_FALSE(open(attested.ToString())->Request(other, MessageEntryType_StreamOp, "CreateConnection"));
    EXPECT_FALSE(open(attested.ToString())->Request(NodeID::GetAny(), MessageEntryType_StreamOp, "CreateConnection"));

    // No CreateConnection
    EXPECT_FALSE(open(attested.ToString())->Request(attested, MessageEntryType_ConnectClient, "", svc));

    // Another NodeID after CreateConnection
    c = open(attested.ToString());
    EXPECT_TRUE(c->Request(attested, MessageEntryType_StreamOp, "CreateConnection"));
    EXPECT_FALSE(c->Request(other, MessageEntryType_ConnectClient, "", svc));

    // Without an attested NodeID, any client is accepted
    c = open("");
    EXPECT_TRUE(c->Request(other, MessageEntryType_StreamOp, "CreateConnection"));
    EXPECT_TRUE(c->Request(other, MessageEntryType_ConnectClient, "", svc));
}

TEST(ManagedTransport, IdentityGainedDuringHandshake)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    const NodeID id = NodeID::NewUniqueID();
    std::atomic<int> handshakes{0};
    TestBrokerPolicy policy;
    policy.assign_nodename_prefix = "worker";
    // Stands for another broker that answers first
    policy.on_handshake = [&] {
        if (handshakes++ == 0)
            n->SetNodeID(id);
        else if (handshakes == 2)
            n->SetNodeName("gained_name");
    };
    BrokerFixture b(policy);
    RR_SHARED_PTR<ManagedTransport> t =
        RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, std::vector<std::string>{"rr+workers"});
    n->RegisterTransport(t);
    t->Start();
    EXPECT_EQ(handshakes.load(), 3);
    EXPECT_EQ(n->NodeID(), id);
    EXPECT_EQ(n->NodeName(), "gained_name");
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("gained_name");
    ASSERT_TRUE(m);
    EXPECT_EQ(m->nodeid, id);
    EXPECT_TRUE(WaitFor([&] { return b.broker->MemberCount() == 1; }));
    n->Shutdown();

    // A member on an inherited socket can't repeat the handshake
    RR_SHARED_PTR<RobotRaconteurNode> n2 = NewNode();
    TestBrokerPolicy policy2;
    policy2.on_handshake = [&] { n2->SetNodeID(NodeID::NewUniqueID()); };
    BrokerFixture b2(policy2);
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    ASSERT_GE(fd, 0);
    sockaddr_un a = {};
    a.sun_family = AF_UNIX;
    std::strncpy(a.sun_path, b2.broker->control_path.c_str(), sizeof(a.sun_path) - 1);
    ASSERT_EQ(::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)), 0);
    RR_SHARED_PTR<ManagedTransport> t2 = RR_MAKE_SHARED<ManagedTransport>(
        n2, "fd:" + boost::lexical_cast<std::string>(fd), std::vector<std::string>{"rr+workers"});
    n2->RegisterTransport(t2);
    EXPECT_THROW(t2->Start(), ConnectionException);
    n2->Shutdown();
}

TEST(ManagedTransport, ServicesChangedAfterHandshake)
{
    std::string dir = MakeTempDir();
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    n->SetNodeName("quiet_server");
    auto has_nonce = [&](BrokerFixture& b) {
        RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("quiet_server");
        if (!m)
            return false;
        std::lock_guard<std::mutex> l(m->info_lock);
        return !m->service_nonce.empty() && m->service_nonce == n->GetServiceStateNonce();
    };
    // No service is registered or changed during the test
    {
        BrokerFixture b(TestBrokerPolicy(), dir);
        std::map<std::string, std::string> options = {{"role", "server"}, {"reconnect_period", "100"}};
        RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(
            n, b.broker->control_path, std::vector<std::string>{"rr+workers"}, options);
        n->RegisterTransport(t);
        t->Start();
        EXPECT_TRUE(WaitFor([&] { return has_nonce(b); }));
    }
    BrokerFixture b2(TestBrokerPolicy(), dir);
    EXPECT_TRUE(WaitFor([&] { return has_nonce(b2); }));
    n->Shutdown();
}

TEST(ManagedTransport, LocalNodeServicesSchemeAndSize)
{
    TestBrokerPolicy policy;
    policy.refuse_scheme = "rr+refused";
    BrokerFixture b(policy);
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    n->SetNodeName("two_schemes");
    std::map<std::string, std::string> options = {{"role", "server"}};
    RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(
        n, b.broker->control_path, std::vector<std::string>{"rr+refused", "rr+workers"}, options);
    n->RegisterTransport(t);
    t->Start();
    RobotRaconteurTestServiceSupport s;
    RR_SHARED_PTR<TcpTransport> unused_tcp = RR_MAKE_SHARED<TcpTransport>(n);
    s.RegisterServices(unused_tcp, n);
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("two_schemes");
    ASSERT_TRUE(m);

    for (const std::string scheme : {"", "rr+refused", "rr+workers"})
    {
        RR_INTRUSIVE_PTR<MessageEntry> req =
            CreateMessageEntry(MessageEntryType_FunctionCallReq, "GetLocalNodeServices");
        if (!scheme.empty())
            mtu::AddString(req, "scheme", scheme);
        // Larger than the 4 MiB that the control link used to accept
        req->AddElement("padding", AllocateRRArray<uint8_t>(6 * 1024 * 1024));
        RR_INTRUSIVE_PTR<MessageEntry> ret = m->Request(req);
        auto services = b.node->UnpackMapType<int32_t, RobotRaconteurServiceIndex::ServiceInfo>(
            ret->FindElement("services")->CastDataToNestedList());
        ASSERT_FALSE(services->empty());
        std::string url = RRArrayToString(services->begin()->second->ConnectionURL->at(1));
        EXPECT_TRUE(boost::starts_with(url, "rr+workers:///?nodeid=")) << url;
    }
    n->Shutdown();
}

TEST(ManagedTransport, Revocation)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    uint64_t id = boost::lexical_cast<uint64_t>(ct->GetConnectionAttributes(obj)["connection_id"]);
    b.broker->Revoke(id);
    EXPECT_TRUE(WaitFor([&] {
        try
        {
            obj->func3(1, 2);
            return false;
        }
        catch (std::exception&)
        {
            return true;
        }
    }));
}

namespace
{
bool IsConnectionClosed(const RR_SHARED_PTR<testroot>& obj)
{
    try
    {
        obj->func3(1, 2);
        return false;
    }
    catch (std::exception&)
    {
        return true;
    }
}
} // namespace

TEST(ManagedTransport, RevocationOfPendingStreams)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("managed_server");
    ASSERT_TRUE(m);
    auto revoke = [&](uint64_t id) {
        RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "CloseConnections");
        mtu::AddUInt64Array(req, "connection_ids", std::vector<uint64_t>{id});
        m->Request(req);
    };

    // While the listener waits: it is gone when the member answers
    std::string ticket = mtu::NewTicket(b.broker->node.get());
    std::string addr = b.broker->SendIncomingDirect(m, ticket, 5001);
    EXPECT_TRUE(FileExists(addr));
    revoke(5001);
    EXPECT_FALSE(FileExists(addr));
    EXPECT_EQ(RawPreface(addr, Ticket(ticket)), 0xFFFF);

    // After the dial, before the preface: no OK reply
    ticket = mtu::NewTicket(b.broker->node.get());
    addr = b.broker->SendIncomingDirect(m, ticket, 5002);
    {
        boost::asio::io_context io;
        boost::asio::local::stream_protocol::socket s(io);
        s.connect(boost::asio::local::stream_protocol::endpoint(addr));
        EXPECT_TRUE(WaitFor([&] { return !FileExists(addr); }));
        revoke(5002);
        boost::system::error_code ec;
        boost::asio::write(s, boost::asio::buffer(mtu::EncodePreface(Ticket(ticket))), ec);
        uint8_t reply[8];
        boost::asio::read(s, boost::asio::buffer(reply), ec);
        EXPECT_TRUE(ec);
    }

    // Revoked before the request: refused
    revoke(5003);
    EXPECT_THROW(b.broker->SendIncomingDirect(m, mtu::NewTicket(b.broker->node.get()), 5003), ConnectionException);
    // Other ids still work
    ticket = mtu::NewTicket(b.broker->node.get());
    EXPECT_EQ(RawPreface(b.broker->SendIncomingDirect(m, ticket, 5004), Ticket(ticket)), mtu::PrefaceStatus_OK);
}

TEST(ManagedTransport, RevocationOfPendingOutgoing)
{
    TestBrokerPolicy policy;
    policy.bogus_direct_address = true;
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    client.Attach(b.broker->control_path, "rr+workers");

    // The client retries the missing listener for 2 s and then would ask for relay mode
    std::future<bool> failed = std::async(std::launch::async, [&] {
        try
        {
            client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
            return false;
        }
        catch (ConnectionException&)
        {
            return true;
        }
    });
    ASSERT_TRUE(WaitFor([&] { return b.broker->ConnectionCount() == 1; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    auto start = std::chrono::steady_clock::now();
    b.broker->Revoke(TestBroker::first_conn_id);
    EXPECT_TRUE(failed.get());
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::milliseconds(1000));
}

TEST(ManagedTransport, DirectStreamsReportClosed)
{
    BrokerFixture b;
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    client.Attach(b.broker->control_path, "rr+workers");
    for (int i = 0; i < 3; i++)
    {
        RR_SHARED_PTR<testroot> obj =
            client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
        EXPECT_EQ(b.broker->ConnectionCount(), 1u);
        client.node->DisconnectService(obj);
        EXPECT_TRUE(WaitFor([&] { return b.broker->ConnectionCount() == 0; }));
    }
}

TEST(ManagedTransport, RevocationAfterReconnect)
{
    std::map<std::string, std::string> fast = {{"reconnect_period", "200"}};
    for (bool while_down : {false, true})
    {
        BrokerFixture b;
        ManagedServer server(b.broker->control_path, "rr+workers", "managed_server", fast);
        ManagedClient client;
        RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers", fast);
        RR_SHARED_PTR<testroot> obj =
            client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
        uint64_t id = boost::lexical_cast<uint64_t>(ct->GetConnectionAttributes(obj)["connection_id"]);

        // Only the control links drop
        std::vector<RR_SHARED_PTR<TestBrokerMember> > ms;
        {
            std::lock_guard<std::mutex> l(b.broker->lock);
            ms = b.broker->members;
        }
        for (auto& m : ms)
            m->Close();
        if (while_down)
            b.broker->Revoke(id);
        EXPECT_TRUE(WaitFor([&] { return b.broker->resumed_count == 2; }));
        if (!while_down)
        {
            EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
            b.broker->Revoke(id);
        }
        EXPECT_TRUE(WaitFor([&] { return IsConnectionClosed(obj); }));
    }
}

TEST(ManagedTransport, RevocationIgnoresEarlierSession)
{
    // An older broker sends no session id: then every handshake starts a new session
    for (bool send_session : {true, false})
    {
        std::string dir = MakeTempDir();
        std::map<std::string, std::string> fast = {{"reconnect_period", "200"}};
        TestBrokerPolicy policy;
        policy.send_session = send_session;
        std::unique_ptr<BrokerFixture> b(new BrokerFixture(policy, dir));
        ManagedServer server(b->broker->control_path, "rr+workers", "managed_server", fast);
        ManagedClient client;
        RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b->broker->control_path, "rr+workers", fast);
        std::string url = "rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService";
        RR_SHARED_PTR<testroot> old = client.Connect(url);
        std::string old_id = ct->GetConnectionAttributes(old)["connection_id"];

        b.reset();
        EXPECT_TRUE(WaitFor([&] { return !ct->IsBrokerConnected() && !server.transport->IsBrokerConnected(); }));
        b.reset(new BrokerFixture(policy, dir));
        EXPECT_TRUE(WaitFor([&] { return b->broker->MemberCount() == 2; }));
        EXPECT_TRUE(WaitFor([&] { return ct->IsBrokerConnected() && server.transport->IsBrokerConnected(); }));
        // The new broker numbers its connections from the start again
        RR_SHARED_PTR<testroot> obj = client.Connect(url);
        EXPECT_EQ(ct->GetConnectionAttributes(obj)["connection_id"], old_id);
        b->broker->Revoke(boost::lexical_cast<uint64_t>(old_id));
        EXPECT_TRUE(WaitFor([&] { return IsConnectionClosed(obj); }));
        EXPECT_DOUBLE_EQ(old->func3(1, 2), 3);
    }
}

TEST(ManagedTransport, InheritedSocketIsCloseOnExec)
{
    int fds[2];
    ASSERT_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);
    ASSERT_EQ(::fcntl(fds[0], F_GETFD) & FD_CLOEXEC, 0);
    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    {
        RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(
            n, static_cast<int64_t>(fds[0]), std::vector<std::string>{"rr+fd"}, std::map<std::string, std::string>());
        EXPECT_NE(::fcntl(fds[0], F_GETFD) & FD_CLOEXEC, 0);
    }
    // A descriptor that is not open
    EXPECT_THROW(RR_MAKE_SHARED<ManagedTransport>(n, static_cast<int64_t>(1000000), std::vector<std::string>{"rr+fd"},
                                                  std::map<std::string, std::string>()),
                 InvalidArgumentException);
    ::close(fds[1]);
    n->Shutdown();
}

TEST(ManagedTransport, BrokerLossKeepsDirect)
{
    std::string dir = MakeTempDir();
    std::map<std::string, std::string> fast = {{"reconnect_period", "200"}};
    std::unique_ptr<BrokerFixture> b(new BrokerFixture(TestBrokerPolicy(), dir));
    ManagedServer server(b->broker->control_path, "rr+workers", "managed_server", fast);
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b->broker->control_path, "rr+workers", fast);
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");

    b.reset();
    EXPECT_TRUE(WaitFor([&] { return !ct->IsBrokerConnected() && !server.transport->IsBrokerConnected(); }));
    // The default broker-loss policy keeps direct connections
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    EXPECT_THROW(client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService"),
                 ConnectionException);

    // A restarted broker is rejoined automatically
    b.reset(new BrokerFixture(TestBrokerPolicy(), dir));
    EXPECT_TRUE(WaitFor([&] { return ct->IsBrokerConnected() && server.transport->IsBrokerConnected(); }));
    EXPECT_TRUE(WaitFor([&] { return b->broker->MemberCount() == 2; }));
    RR_SHARED_PTR<testroot> obj2 =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj2->func3(2, 2), 4);
}

TEST(ManagedTransport, BrokerLossClosesDirect)
{
    TestBrokerPolicy policy;
    policy.close_direct_on_broker_loss = true;
    BrokerFixture b(policy);
    ManagedServer server(b.broker->control_path, "rr+workers", "managed_server");
    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");
    RR_SHARED_PTR<testroot> obj =
        client.Connect("rr+workers:///?nodename=managed_server&service=RobotRaconteurTestService");
    EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
    b.broker->Close();
    EXPECT_TRUE(WaitFor([&] {
        try
        {
            obj->func3(1, 2);
            return false;
        }
        catch (std::exception&)
        {
            return true;
        }
    }));
}

TEST(ManagedTransport, EnvironmentAndInheritedSocket)
{
    TestBrokerPolicy policy;
    policy.token = "envtoken";
    BrokerFixture b(policy);

    {
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        std::string v = "rr+env1,rr+env2@" + b.broker->control_path + "#envtoken";
        setenv("ROBOTRACONTEUR_MANAGED_BROKERS", v.c_str(), 1);
        std::vector<RR_SHARED_PTR<ManagedTransport> > ts = ManagedTransport::CreateFromEnvironment(n);
        unsetenv("ROBOTRACONTEUR_MANAGED_BROKERS");
        ASSERT_EQ(ts.size(), 1u);
        EXPECT_TRUE(ts[0]->IsBrokerConnected());
        EXPECT_EQ(ts[0]->GetSchemes(), (std::vector<std::string>{"rr+env1", "rr+env2"}));
        EXPECT_EQ(ts[0]->GetBrokerNodeID(), b.node->NodeID());
        n->Shutdown();
    }

    {
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        EXPECT_TRUE(ManagedTransport::CreateFromEnvironment(n).empty());
        n->Shutdown();
    }

    {
        // A socket inherited from the broker, here connected by the test
        int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
        ASSERT_GE(fd, 0);
        sockaddr_un addr = {};
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, b.broker->control_path.c_str(), sizeof(addr.sun_path) - 1);
        ASSERT_EQ(::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)), 0);

        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        std::string v = "rr+fd@fd:" + boost::lexical_cast<std::string>(fd) + "#envtoken";
        setenv("ROBOTRACONTEUR_MANAGED_BROKERS", v.c_str(), 1);
        std::vector<RR_SHARED_PTR<ManagedTransport> > ts = ManagedTransport::CreateFromEnvironment(n);
        unsetenv("ROBOTRACONTEUR_MANAGED_BROKERS");
        ASSERT_EQ(ts.size(), 1u);
        EXPECT_TRUE(ts[0]->IsBrokerConnected());
        n->Shutdown();
    }
}

TEST(ManagedTransport, IdentityAssignmentAndExclusive)
{
    TestBrokerPolicy policy;
    policy.assign_nodename_prefix = "worker";
    policy.exclusive = true;
    BrokerFixture b(policy);

    RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
    RR_SHARED_PTR<ManagedTransport> t =
        RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, std::vector<std::string>{"rr+workers"});
    n->RegisterTransport(t);
    t->Start();
    EXPECT_TRUE(t->IsExclusiveRequested());
    std::string name;
    ASSERT_TRUE(n->TryGetNodeName(name));
    EXPECT_EQ(name, "worker1");
    NodeID id;
    ASSERT_TRUE(n->TryGetNodeID(id));
    RR_SHARED_PTR<TestBrokerMember> m = b.broker->FindMember("worker1");
    ASSERT_TRUE(m);
    EXPECT_EQ(m->nodeid, id);

    // A node that already has an identity keeps it
    RR_SHARED_PTR<RobotRaconteurNode> n2 = NewNode();
    n2->SetNodeName("fixed_name");
    RR_SHARED_PTR<ManagedTransport> t2 =
        RR_MAKE_SHARED<ManagedTransport>(n2, b.broker->control_path, std::vector<std::string>{"rr+workers"});
    n2->RegisterTransport(t2);
    t2->Start();
    EXPECT_EQ(n2->NodeName(), "fixed_name");
    EXPECT_TRUE(b.broker->FindMember("fixed_name") != nullptr);

    n->Shutdown();
    n2->Shutdown();
}

TEST(ManagedTransport, BrokerIdentity)
{
    TestBrokerPolicy policy;
    policy.broker_identity_token = "broker-node";
    BrokerFixture b(policy);
    const NodeID broker_id = b.node->NodeID();
    const std::vector<std::string> schemes{"rr+workers"};

    {
        // Not connected yet
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, schemes);
        EXPECT_THROW(t->GetBrokerServiceURL("svc"), InvalidOperationException);
        n->Shutdown();
    }

    // A member cannot register the broker's NodeID
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        std::map<std::string, std::string> o = {{"role", "server"}, {"nodeid", broker_id.ToString()}};
        RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, schemes, o);
        n->RegisterTransport(t);
        EXPECT_ANY_THROW(t->Start());
        EXPECT_FALSE(t->IsBrokerConnected());
        n->Shutdown();
    }

    ManagedClient client;
    RR_SHARED_PTR<ManagedTransport> ct = client.Attach(b.broker->control_path, "rr+workers");
    EXPECT_EQ(ct->GetBrokerNodeID(), broker_id);
    std::string url = ct->GetBrokerServiceURL("RobotRaconteurTestService");
    EXPECT_EQ(url, "rr+workers:///?nodeid=" + broker_id.ToString("D") + "&service=RobotRaconteurTestService");
    EXPECT_THROW(ct->GetBrokerServiceURL(""), InvalidArgumentException);
    EXPECT_THROW(ct->GetBrokerServiceURL("a&b"), InvalidArgumentException);

    // No broker identity member yet
    EXPECT_ANY_THROW(client.Connect(url));

    {
        // The designated member is registered with the broker's NodeID and serves as the broker
        std::map<std::string, std::string> o = {{"token", "broker-node"}};
        ManagedServer broker_node(b.broker->control_path, "rr+workers", "broker_node", o);
        EXPECT_EQ(broker_node.node->NodeID(), broker_id);

        RR_SHARED_PTR<testroot> obj = client.Connect(url);
        EXPECT_DOUBLE_EQ(obj->func3(1, 2), 3);
        EXPECT_TRUE(ct->IsSecurePeerIdentityVerified(obj));
        EXPECT_EQ(ct->GetSecurePeerIdentity(obj), ct->GetBrokerNodeID().ToString());
        client.node->DisconnectService(obj);

        // A second designated member is refused
        {
            RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
            std::map<std::string, std::string> o2 = {{"role", "server"}, {"token", "broker-node"}};
            RR_SHARED_PTR<ManagedTransport> t =
                RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, schemes, o2);
            n->RegisterTransport(t);
            EXPECT_ANY_THROW(t->Start());
            n->Shutdown();
        }
    }

    // A designated member that already has another NodeID is refused
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = NewNode();
        n->SetNodeID(NodeID::NewUniqueID());
        std::map<std::string, std::string> o = {{"role", "server"}, {"token", "broker-node"}};
        RR_SHARED_PTR<ManagedTransport> t = RR_MAKE_SHARED<ManagedTransport>(n, b.broker->control_path, schemes, o);
        n->RegisterTransport(t);
        EXPECT_ANY_THROW(t->Start());
        n->Shutdown();
    }

    ct->Close();
}

// Interop with an external broker, e.g. the Rust robotraconteur-managed-broker. Skipped unless
// RR_MANAGED_INTEROP_BROKER names its control socket. Optional:
//   RR_MANAGED_INTEROP_SCHEME       scheme (default rr+workers)
//   RR_MANAGED_INTEROP_MODE         expected data mode (direct or broker)
//   RR_MANAGED_INTEROP_RUST_SERVER  node name of a Rust member serving the test services
//   RR_MANAGED_INTEROP_RUST_CLIENT  path of the Rust managed_test_client example
namespace
{
std::string InteropEnv(const char* n, const std::string& def = "")
{
    const char* v = std::getenv(n);
    return (v && *v) ? std::string(v) : def;
}

// ServiceTestClient uses the singleton node; attach it for the scope of a test.
struct SingletonManagedClient
{
    RR_SHARED_PTR<RobotRaconteurNode> node;
    RR_SHARED_PTR<ManagedTransport> transport;

    SingletonManagedClient(const std::string& broker, const std::string& scheme)
    {
        node = RobotRaconteurNode::sp();
        node->SetLogLevelFromEnvVariable();
        std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
        for (auto& f : types)
        {
            if (!node->IsServiceTypeRegistered(f->GetServiceName()))
                node->RegisterServiceType(f);
        }
        std::map<std::string, std::string> opts = {{"role", "client"}};
        transport = RR_MAKE_SHARED<ManagedTransport>(node, broker, std::vector<std::string>{scheme}, opts);
        node->RegisterTransport(transport);
        transport->Start();
    }

    ~SingletonManagedClient() { transport->Close(); }
};
} // namespace

TEST(ManagedTransportInterop, CxxMembersViaExternalBroker)
{
    std::string broker = InteropEnv("RR_MANAGED_INTEROP_BROKER");
    if (broker.empty())
        GTEST_SKIP() << "RR_MANAGED_INTEROP_BROKER not set";
    std::string scheme = InteropEnv("RR_MANAGED_INTEROP_SCHEME", "rr+workers");
    ManagedServer server(broker, scheme, "cxx_interop_server");
    SingletonManagedClient client(broker, scheme);
    RR_SHARED_PTR<ManagedTransport> ct = client.transport;
    EXPECT_FALSE(ct->GetBrokerNodeID().IsAnyNode());

    std::vector<NodeInfo2> n = client.node->FindNodeByName("cxx_interop_server", std::vector<std::string>{scheme});
    ASSERT_EQ(n.size(), 1u);
    EXPECT_EQ(n[0].NodeID, server.node->NodeID());

    std::string base = scheme + ":///?nodename=cxx_interop_server";
    ServiceTestClient c;
    c.RunFullTest(base + "&service=RobotRaconteurTestService", base + "&service=RobotRaconteurTestService_auth");

    RR_SHARED_PTR<RRObject> obj = client.node->ConnectService(base + "&service=RobotRaconteurTestService");
    std::map<std::string, std::string> attrs = ct->GetConnectionAttributes(obj);
    EXPECT_EQ(attrs["verified"], "true");
    EXPECT_TRUE(ct->IsSecurePeerIdentityVerified(obj));
    std::string mode = InteropEnv("RR_MANAGED_INTEROP_MODE");
    if (!mode.empty())
    {
        EXPECT_EQ(attrs["mode"], mode);
    }
}

TEST(ManagedTransportInterop, CxxClientRustServer)
{
    std::string broker = InteropEnv("RR_MANAGED_INTEROP_BROKER");
    std::string rust_server = InteropEnv("RR_MANAGED_INTEROP_RUST_SERVER");
    if (broker.empty() || rust_server.empty())
        GTEST_SKIP() << "RR_MANAGED_INTEROP_BROKER or RR_MANAGED_INTEROP_RUST_SERVER not set";
    std::string scheme = InteropEnv("RR_MANAGED_INTEROP_SCHEME", "rr+workers");
    SingletonManagedClient client(broker, scheme);
    RR_SHARED_PTR<ManagedTransport> ct = client.transport;

    std::vector<ServiceInfo2> found = client.node->FindServiceByType("com.robotraconteur.testing.TestService1.testroot",
                                                                     std::vector<std::string>{scheme});
    bool found_rust = false;
    for (auto& s : found)
    {
        if (s.NodeName == rust_server && s.Name == "RobotRaconteurTestService")
            found_rust = true;
    }
    EXPECT_TRUE(found_rust);

    std::string base = scheme + ":///?nodename=" + rust_server;
    ServiceTestClient c;
    c.RunFullTest(base + "&service=RobotRaconteurTestService", base + "&service=RobotRaconteurTestService_auth");
    ServiceTestClient2 c2;
    c2.RunFullTest(base + "&service=RobotRaconteurTestService2");

    RR_SHARED_PTR<RRObject> obj = client.node->ConnectService(base + "&service=RobotRaconteurTestService");
    std::map<std::string, std::string> attrs = ct->GetConnectionAttributes(obj);
    EXPECT_EQ(attrs["verified"], "true");
    std::string mode = InteropEnv("RR_MANAGED_INTEROP_MODE");
    if (!mode.empty())
    {
        EXPECT_EQ(attrs["mode"], mode);
    }
}

TEST(ManagedTransportInterop, RustClientCxxServer)
{
    std::string broker = InteropEnv("RR_MANAGED_INTEROP_BROKER");
    std::string rust_client = InteropEnv("RR_MANAGED_INTEROP_RUST_CLIENT");
    if (broker.empty() || rust_client.empty())
        GTEST_SKIP() << "RR_MANAGED_INTEROP_BROKER or RR_MANAGED_INTEROP_RUST_CLIENT not set";
    std::string scheme = InteropEnv("RR_MANAGED_INTEROP_SCHEME", "rr+workers");
    ManagedServer server(broker, scheme, "cxx_for_rust");
    std::string cmd = "'" + rust_client + "' '" + broker + "' '" + scheme + "' cxx_for_rust";
    int rc = std::system(cmd.c_str());
    EXPECT_EQ(rc, 0) << cmd;
}

#else

// Older Boost: nothing to test here, the test broker cannot be built
TEST(ManagedTransport, RequiresBoost166) {}

#endif

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);
    int ret = RUN_ALL_TESTS();
    RobotRaconteurNode::s()->Shutdown();
    return ret;
}
