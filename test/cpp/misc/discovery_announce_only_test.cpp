// Regression test: IPNodeDiscovery::handle_receive returned without starting the next receive when the node was
// announcing but not listening for other nodes, so the first UDP packet stopped the receive loop and the node never
// answered a discovery request.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

using namespace RobotRaconteur;
using boost::asio::ip::udp;

namespace
{
const uint16_t announce_port = 48653;

// Wait for a node announce packet from the node with ID node_id. Packets of other nodes are ignored.
bool wait_announce(udp::socket& s, const std::string& node_id, int timeout_ms)
{
    boost::posix_time::ptime start = boost::posix_time::microsec_clock::universal_time();
    while ((boost::posix_time::microsec_clock::universal_time() - start).total_milliseconds() < timeout_ms)
    {
        char buf[4096];
        udp::endpoint from;
        boost::system::error_code ec;
        size_t n = s.receive_from(boost::asio::buffer(buf, sizeof(buf)), from, 0, ec);
        if (ec)
        {
            boost::this_thread::sleep(boost::posix_time::milliseconds(10));
            continue;
        }
        std::string packet(buf, n);
        if (packet.find("Robot Raconteur Node Discovery Packet\n" + node_id) == 0)
        {
            return true;
        }
    }
    return false;
}

void send_request(udp::socket& s)
{
    std::string request = "Robot Raconteur Discovery Request Packet\n" + NodeID::NewUniqueID().ToString() + "\n\n";
    boost::system::error_code ec;
    s.send_to(boost::asio::buffer(request), udp::endpoint(boost::asio::ip::address_v4::loopback(), announce_port), 0,
              ec);
    // The loopback broadcast reaches every socket bound to the port, also when another process is bound to it
    s.send_to(boost::asio::buffer(request), udp::endpoint(boost::asio::ip::address_v4(0x7FFFFFFFul), announce_port), 0,
              ec); // 127.255.255.255
}
} // namespace

TEST(TcpTransport, AnnounceOnlyNodeAnswersDiscoveryRequests)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    std::string node_id = node->NodeID().ToString();

    RR_BOOST_ASIO_IO_CONTEXT ioc;
    udp::socket s(ioc);
    s.open(udp::v4());
    s.set_option(udp::socket::reuse_address(true));
    s.set_option(udp::socket::broadcast(true));
    s.bind(udp::endpoint(boost::asio::ip::address_v4::any(), announce_port));
    s.non_blocking(true);

    RR_SHARED_PTR<TcpTransport> t = RR_MAKE_SHARED<TcpTransport>(node);
    t->StartServer(0, true);
    node->RegisterTransport(t);
    // Announce only: the node is not listening for other nodes
    t->EnableNodeAnnounce(IPNodeDiscoveryFlags_IPV4_BROADCAST);

    // The first announce is sent 500 ms after announcing starts. The next periodic announce is 55 s later.
    ASSERT_TRUE(wait_announce(s, node_id, 5000)) << "initial announce was not received";

    // Every discovery request is answered with an announce
    for (int i = 0; i < 3; i++)
    {
        send_request(s);
        EXPECT_TRUE(wait_announce(s, node_id, 5000)) << "discovery request " << i << " was not answered";
    }

    node->Shutdown();
}
