// Regression test: when a node was shut down, the closed callbacks of the pipe endpoints of its services were not
// called. The callbacks were posted to the thread pool without the flag that allows this during a shutdown, which wire
// connections use.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest.h"
#include "robotraconteur_generated.h"
#include "service_test_utils.h"

using namespace RobotRaconteur;
using namespace RobotRaconteur::test;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService1;

namespace
{
typedef PipeEndpoint<RR_INTRUSIVE_PTR<RRArray<double> > > endpoint_type;

struct pipe_closed_state
{
    AutoResetEvent closed;
    boost::atomic<int> connected_count;
    boost::atomic<int> closed_count;

    pipe_closed_state() : connected_count(0), closed_count(0) {}

    void on_closed(const RR_SHARED_PTR<endpoint_type>&)
    {
        closed_count++;
        closed.Set();
    }

    void on_connect(const RR_SHARED_PTR<endpoint_type>& ep)
    {
        connected_count++;
        ep->SetPipeEndpointClosedCallback(boost::bind(&pipe_closed_state::on_closed, this, RR_BOOST_PLACEHOLDERS(_1)));
    }

    // Shutdown listeners run after the services have been closed and before the thread pool is stopped
    void on_shutdown() { closed.WaitOne(5000); }
};
} // namespace

TEST(RobotRaconteurService, PipeClosedCallbackOnNodeShutdown)
{
    // Declared before the server, so it outlives the service that calls it
    pipe_closed_state state;
    TestServerNodeConfig server("pipe_closed_callback_shutdown_server");
    RR_SHARED_PTR<RobotRaconteurTest_testroot> obj =
        RR_MAKE_SHARED<RobotRaconteurTest_testroot>(server.server->GetTcpTransport());
    server.node->RegisterService("pipe_closed_service", "com.robotraconteur.testing.TestService1", obj);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    client_node->Init();
    ClientNodeSetup client_setup(client_node, ROBOTRACONTEUR_SERVICE_TYPES);
    RR_SHARED_PTR<testroot> c =
        rr_cast<testroot>(client_node->ConnectService(server.GetServiceURL("pipe_closed_service")));

    obj->get_p1()->SetPipeConnectCallback(
        boost::bind(&pipe_closed_state::on_connect, &state, RR_BOOST_PLACEHOLDERS(_1)));
    RR_SHARED_PTR<endpoint_type> ep = c->get_p1()->Connect(-1);
    ASSERT_EQ(state.connected_count.load(), 1);
    EXPECT_EQ(state.closed_count.load(), 0);

    server.node->AddShutdownListener(boost::bind(&pipe_closed_state::on_shutdown, &state));
    server.node->Shutdown();
    EXPECT_EQ(state.closed_count.load(), 1);
}
