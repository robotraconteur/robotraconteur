// Regression tests: when a TcpTransport connect timed out, or one of its candidate addresses connected, TcpConnector
// left the sockets of the other candidates open, so the operating system kept trying to connect them for up to about
// two minutes.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

#include "TcpTransport_private.h"

#include <fstream>
#include <sstream>

using namespace RobotRaconteur;
using boost::asio::ip::tcp;

namespace
{
// Number of IPv4 sockets in the SYN-SENT state with this remote port
int count_syn_sent(uint16_t port)
{
    std::ifstream f("/proc/net/tcp");
    std::string line;
    std::getline(f, line);
    int count = 0;
    while (std::getline(f, line))
    {
        std::istringstream ss(line);
        std::string sl;
        std::string local;
        std::string remote;
        std::string state;
        ss >> sl >> local >> remote >> state;
        unsigned int p = 0;
        std::istringstream(remote.substr(remote.find(':') + 1)) >> std::hex >> p;
        if (state == "02" && p == port)
            count++;
    }
    return count;
}

void connect_thread(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& url)
{
    try
    {
        node->ConnectService(url);
    }
    catch (std::exception&)
    {}
}

// A connection that is never accepted fills the listen queue. Linux then drops new SYN packets to the port
struct silent_port
{
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::acceptor acceptor;
    tcp::socket filler;
    uint16_t port;
    silent_port() : acceptor(ioc), filler(ioc), port(0)
    {
        acceptor.open(tcp::v4());
        acceptor.bind(tcp::endpoint(boost::asio::ip::address_v4::loopback(), 0));
        acceptor.listen(0);
        filler.connect(acceptor.local_endpoint());
        port = acceptor.local_endpoint().port();
    }
};

struct connect_result
{
    AutoResetEvent done;
    RR_SHARED_PTR<ITransportConnection> connection;
    void handler(const RR_SHARED_PTR<ITransportConnection>& c, const RR_SHARED_PTR<RobotRaconteurException>& err)
    {
        RR_UNUSED(err);
        connection = c;
        done.Set();
    }
};

bool wait_syn_sent(uint16_t port, bool present, int timeout_ms)
{
    for (int i = 0; i < timeout_ms / 10; i++)
    {
        if ((count_syn_sent(port) > 0) == present)
            return true;
        boost::this_thread::sleep(boost::posix_time::milliseconds(10));
    }
    return false;
}
} // namespace

TEST(TcpTransport, ConnectTimeoutClosesSockets)
{
    silent_port silent;
    uint16_t port = silent.port;

    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    RR_SHARED_PTR<TcpTransport> t = RR_MAKE_SHARED<TcpTransport>(node);
    t->SetDefaultConnectTimeout(1000);
    node->RegisterTransport(t);

    std::string url = "rr+tcp://127.0.0.1:" + boost::lexical_cast<std::string>(port) + "/?service=none";
    boost::thread th(boost::bind(&connect_thread, node, url));
    EXPECT_TRUE(wait_syn_sent(port, true, 900));
    th.join();
    EXPECT_TRUE(wait_syn_sent(port, false, 2000)) << "the socket is still connecting after the connect timed out";

    node->Shutdown();
}

TEST(TcpTransport, ConnectClosesLosingCandidateSockets)
{
    silent_port silent;

    RR_SHARED_PTR<RobotRaconteurNode> server_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    server_node->Init();
    RR_SHARED_PTR<TcpTransport> server_t = RR_MAKE_SHARED<TcpTransport>(server_node);
    server_node->RegisterTransport(server_t);
    server_t->StartServer(0);

    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    RR_SHARED_PTR<TcpTransport> t = RR_MAKE_SHARED<TcpTransport>(node);
    node->RegisterTransport(t);

    // The candidates are normally the addresses of one host name. Use two URLs to not depend on the name resolution
    std::vector<std::string> urls;
    urls.push_back("rr+tcp://127.0.0.1:" + boost::lexical_cast<std::string>(silent.port) + "/?service=none");
    urls.push_back("rr+tcp://127.0.0.1:" + boost::lexical_cast<std::string>(server_t->GetListenPort()) +
                   "/?service=none");
    connect_result r;
    RR_SHARED_PTR<detail::TcpConnector> c = RR_MAKE_SHARED<detail::TcpConnector>(t);
    c->Connect(urls, 1,
               boost::bind(&connect_result::handler, &r, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
    EXPECT_TRUE(r.done.WaitOne(5000));
    EXPECT_TRUE(r.connection);
    EXPECT_TRUE(wait_syn_sent(silent.port, false, 2000)) << "the other candidate is still connecting";

    node->Shutdown();
    server_node->Shutdown();
}
