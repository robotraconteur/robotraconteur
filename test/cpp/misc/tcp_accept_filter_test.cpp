// Regression test: when the StartServer accept_filter rejected a connection, TcpTransport::handle_accept returned
// before starting the next accept, so the server accepted no more connections after the first filtered peer.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

using namespace RobotRaconteur;
using boost::asio::ip::tcp;

namespace
{
// Rejects the first `reject` connections, then accepts
struct counting_filter
{
    RR_SHARED_PTR<boost::mutex> lock;
    RR_SHARED_PTR<int> seen;
    int reject;
    counting_filter(int reject) : lock(RR_MAKE_SHARED<boost::mutex>()), seen(RR_MAKE_SHARED<int>(0)), reject(reject) {}
    bool operator()(const tcp::endpoint& ep)
    {
        RR_UNUSED(ep);
        boost::mutex::scoped_lock l(*lock);
        return (*seen)++ >= reject;
    }
    int count()
    {
        boost::mutex::scoped_lock l(*lock);
        return *seen;
    }
};
} // namespace

TEST(TcpTransport, AcceptContinuesAfterFilteredConnection)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    RR_SHARED_PTR<TcpTransport> t = RR_MAKE_SHARED<TcpTransport>(node);
    counting_filter filter(2);
    t->StartServer(0, true, filter);
    node->RegisterTransport(t);
    int32_t port = t->GetListenPort();

    // Two connections that the filter rejects
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::endpoint ep(boost::asio::ip::address_v4::loopback(), boost::numeric_cast<uint16_t>(port));
    for (int i = 0; i < 2; i++)
    {
        tcp::socket s(ioc);
        s.connect(ep);
        boost::posix_time::ptime start = boost::posix_time::microsec_clock::universal_time();
        while (filter.count() < i + 1 &&
               (boost::posix_time::microsec_clock::universal_time() - start).total_seconds() < 10)
        {
            boost::this_thread::sleep(boost::posix_time::milliseconds(10));
        }
        ASSERT_EQ(filter.count(), i + 1) << "filtered connection " << i << " was not accepted";
    }

    // The server still accepts and serves the next connection
    RR_SHARED_PTR<RobotRaconteurNode> client = RR_MAKE_SHARED<RobotRaconteurNode>();
    client->Init();
    RR_SHARED_PTR<TcpTransport> ct = RR_MAKE_SHARED<TcpTransport>(client);
    ct->SetDefaultConnectTimeout(5000);
    client->RegisterTransport(ct);
    std::string url =
        "rr+tcp://127.0.0.1:" + boost::lexical_cast<std::string>(port) + "/?service=RobotRaconteurServiceIndex";
    RR_SHARED_PTR<RRObject> obj;
    EXPECT_NO_THROW(obj = client->ConnectService(url));
    EXPECT_TRUE(obj);
    EXPECT_EQ(filter.count(), 3);
    if (obj)
    {
        client->DisconnectService(obj);
    }

    client->Shutdown();
    node->Shutdown();
}
