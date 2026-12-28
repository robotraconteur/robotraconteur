// Regression test: when RobotRaconteurNodeSetup threw from its constructor (e.g. the TCP port is in use), its
// destructor never ran, so the node was left running. A program that then returned from main() exited with the thread
// pool and discovery threads still active, and could crash during static destruction.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/asio.hpp>

using namespace RobotRaconteur;

TEST(RobotRaconteurService, NodeSetupFailureShutdown)
{
    // Hold a port so that starting the TCP server fails
    RR_BOOST_ASIO_IO_CONTEXT io;
    boost::asio::ip::tcp::acceptor blocker(io, boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::any(), 0),
                                           false);
    const uint16_t port = blocker.local_endpoint().port();

    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();

    // The original error must reach the caller, not an error from the cleanup
    EXPECT_THROW(RobotRaconteurNodeSetup(node, std::vector<RR_SHARED_PTR<ServiceFactory> >(),
                                         "node_setup_failure_shutdown", port,
                                         RobotRaconteurNodeSetupFlags_ENABLE_TCP_TRANSPORT |
                                             RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_START_SERVER),
                 boost::system::system_error);

    // ReleaseThreadPool() throws InvalidOperationException unless the node is shut down
    try
    {
        node->ReleaseThreadPool();
    }
    catch (InvalidOperationException&)
    {
        ADD_FAILURE() << "the node was left running after node setup failed";
        node->Shutdown();
    }
}
