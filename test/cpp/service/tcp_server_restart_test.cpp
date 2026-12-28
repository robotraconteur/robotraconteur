// Regression test: on Linux a TCP server could not be restarted on the same port for up to a minute after it closed a
// client connection ("Address already in use"), because the old connection was in TIME_WAIT and SO_REUSEADDR was only
// set if ROBOTRACONTEUR_TCP_SERVER_REUSEADDR was set. Linux only.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/asio.hpp>
#include <cstdlib>
#include <sys/socket.h>
#include <sys/time.h>

using namespace RobotRaconteur;

namespace
{
const char* reuseaddr_env = "ROBOTRACONTEUR_TCP_SERVER_REUSEADDR";

struct RestartTestServer
{
    RR_SHARED_PTR<RobotRaconteurNode> node;
    RR_SHARED_PTR<TcpTransport> transport;

    RestartTestServer()
    {
        node = RR_MAKE_SHARED<RobotRaconteurNode>();
        node->Init();
        transport = RR_MAKE_SHARED<TcpTransport>(node);
        node->RegisterTransport(transport);
    }

    void Close()
    {
        if (!node)
            return;
        node->Shutdown();
        node->ReleaseThreadPool();
        transport.reset();
        node.reset();
    }

    ~RestartTestServer() { Close(); }
};

// Bind without SO_REUSEADDR, and return the error
boost::system::error_code plain_bind(uint16_t port)
{
    RR_BOOST_ASIO_IO_CONTEXT io;
    boost::asio::ip::tcp::acceptor a(io, boost::asio::ip::tcp::v4());
    boost::system::error_code ec;
    a.bind(boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::any(), port), ec);
    return ec;
}

// Run a server that closes a client connection before the client does, which leaves the port in TIME_WAIT.
// Returns the port
uint16_t leave_port_in_time_wait()
{
    uint16_t port = 0;
    {
        RR_BOOST_ASIO_IO_CONTEXT io;
        boost::asio::ip::tcp::acceptor a(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::any(), 0),
                                         false);
        port = a.local_endpoint().port();
    }

    RestartTestServer server;
    server.transport->StartServer(port);

    RR_BOOST_ASIO_IO_CONTEXT io;
    boost::asio::ip::tcp::socket client(io);
    client.connect(boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::loopback(), port));
    struct timeval tv = {};
    tv.tv_sec = 5;
    setsockopt(client.native_handle(), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    // Let the server accept the connection
    boost::this_thread::sleep(boost::posix_time::milliseconds(200));

    server.Close();

    // Wait for the server's close before closing the client
    boost::system::error_code ec;
    char c = 0;
    while (!ec)
    {
        client.read_some(boost::asio::buffer(&c, 1), ec);
    }
    EXPECT_EQ(ec, boost::asio::error::eof);
    client.close(ec);
    return port;
}
} // namespace

TEST(RobotRaconteurService, TcpServerRestart)
{
    unsetenv(reuseaddr_env);
    uint16_t port = leave_port_in_time_wait();
    ASSERT_EQ(plain_bind(port), boost::asio::error::address_in_use) << "the test did not leave the port in TIME_WAIT";

    RestartTestServer server;
    EXPECT_NO_THROW(server.transport->StartServer(port));
}

TEST(RobotRaconteurService, TcpServerRestartReuseAddrDisabled)
{
    setenv(reuseaddr_env, "false", 1);
    uint16_t port = leave_port_in_time_wait();

    RestartTestServer server;
    EXPECT_THROW(server.transport->StartServer(port), boost::system::system_error);
    unsetenv(reuseaddr_env);
}

// Two running servers must still not share a port
TEST(RobotRaconteurService, TcpServerPortInUse)
{
    unsetenv(reuseaddr_env);
    RestartTestServer server1;
    uint16_t port = 0;
    {
        RR_BOOST_ASIO_IO_CONTEXT io;
        boost::asio::ip::tcp::acceptor a(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::any(), 0),
                                         false);
        port = a.local_endpoint().port();
    }
    server1.transport->StartServer(port);

    RestartTestServer server2;
    EXPECT_THROW(server2.transport->StartServer(port), boost::system::system_error);
    EXPECT_THROW(server2.transport->StartServer(port, true), boost::system::system_error);
}
