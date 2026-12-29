// Regression test: when a TcpTransport connect timed out, TcpConnector left its candidate sockets open, so the
// operating system kept trying to connect for up to about two minutes.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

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
    // A connection that is never accepted fills the listen queue. Linux then drops new SYN packets
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::acceptor acceptor(ioc);
    acceptor.open(tcp::v4());
    acceptor.bind(tcp::endpoint(boost::asio::ip::address_v4::loopback(), 0));
    acceptor.listen(0);
    tcp::socket filler(ioc);
    filler.connect(acceptor.local_endpoint());
    uint16_t port = acceptor.local_endpoint().port();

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
