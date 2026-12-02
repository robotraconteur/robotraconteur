#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "com__robotraconteur__testing__TestService1.h"
#include "com__robotraconteur__testing__TestService1_stubskel.h"

#include "ServiceTest.h"
#include "robotraconteur_generated.h"
#include "service_test_utils.h"

using namespace RobotRaconteur;
using namespace RobotRaconteur::test;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService1;

// Connects a client to the server node from inside RobotRaconteurNodeSetup, after the intra transport server can be
// found by peers and before the setup returns. IntraTransport::StartServer() ends by passing the other intra server
// nodes in the process to the node's discovery, on the thread running the setup. The test creates a node with a
// NodeName that discovery rejects, and the debug record for that rejection is used to connect the client
class ConnectDuringSetupLogHandler : public LogRecordHandler
{
  public:
    RR_WEAK_PTR<RobotRaconteurNode> server_node;
    RR_SHARED_PTR<RobotRaconteurNode> client_node;
    std::string url;
    bool fired;
    RR_SHARED_PTR<RRObject> client;
    std::string connect_error;

    ConnectDuringSetupLogHandler() : fired(false) {}

    RR_OVIRTUAL void HandleLogRecord(const RRLogRecord& record) RR_OVERRIDE
    {
        if (fired || record.Message.find("invalid NodeName") == std::string::npos)
            return;
        fired = true;

        // The node calls the handler with the log handler lock held. Stop the debug records so that the server
        // node's threads do not wait for that lock while they accept the connection
        RR_SHARED_PTR<RobotRaconteurNode> server_node1 = server_node.lock();
        if (server_node1)
        {
            server_node1->SetLogLevel(RobotRaconteur_LogLevel_Warning);
        }

        try
        {
            client = client_node->ConnectService(url);
        }
        catch (std::exception& exp)
        {
            connect_error = exp.what();
        }
    }
};

// RobotRaconteurNodeSetup used to start a transport's server before registering the transport with the node. A
// client that connected in between got a server endpoint that recorded a transport ID of zero. The connection
// handshake still succeeded, because those replies are sent directly on the transport connection, but the node could
// not find the transport for any later reply, so the client's first request timed out
TEST(RobotRaconteurService, NodeSetupConnectDuringSetup)
{
#ifdef ROBOTRACONTEUR_DISABLE_LOGGING
    // The test uses a log record to connect during node setup
    return;
#else
    const std::string server_nodename = "node_setup_connect_during_setup_server";

    // Discovery accepts a NodeName of at most 128 characters
    RR_SHARED_PTR<RobotRaconteurNode> long_name_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    long_name_node->Init();
    RobotRaconteurNodeSetup long_name_setup(long_name_node, std::vector<RR_SHARED_PTR<ServiceFactory> >(),
                                            "node_setup_connect_during_setup_" + std::string(150, 'a'), 0,
                                            RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT |
                                                RobotRaconteurNodeSetupFlags_INTRA_TRANSPORT_START_SERVER);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    client_node->Init();
    RobotRaconteurNodeSetup client_setup(client_node, ROBOTRACONTEUR_SERVICE_TYPES, "", 0,
                                         RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT);

    RR_SHARED_PTR<RobotRaconteurNode> server_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    server_node->Init();
    // The service is registered before the node setup, so the service types are too
    std::vector<RR_SHARED_PTR<ServiceFactory> > server_service_types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, server_service_types)
    {
        server_node->RegisterServiceType(f);
    }
    RR_SHARED_PTR<RobotRaconteurTest_testroot> service_obj =
        RR_MAKE_SHARED<RobotRaconteurTest_testroot>(RR_SHARED_PTR<TcpTransport>());
    server_node->RegisterService("RobotRaconteurTestService", "com.robotraconteur.testing.TestService1", service_obj);

    RR_SHARED_PTR<ConnectDuringSetupLogHandler> log_handler = RR_MAKE_SHARED<ConnectDuringSetupLogHandler>();
    log_handler->server_node = server_node;
    log_handler->client_node = client_node;
    log_handler->url = "rr+intra:///?nodename=" + server_nodename + "&service=RobotRaconteurTestService";
    server_node->SetLogRecordHandler(log_handler);

    std::vector<std::string> server_args;
    server_args.push_back("--robotraconteur-log-level=DEBUG");
    RobotRaconteurNodeSetup server_setup(server_node, std::vector<RR_SHARED_PTR<ServiceFactory> >(), server_nodename, 0,
                                         RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT |
                                             RobotRaconteurNodeSetupFlags_INTRA_TRANSPORT_START_SERVER,
                                         0, server_args);

    ASSERT_TRUE(log_handler->fired);
    ASSERT_TRUE(log_handler->client) << "Connect during node setup failed: " << log_handler->connect_error;

    // Fail in a few seconds instead of the default 15 if the reply is lost
    client_node->SetRequestTimeout(3000);

    RR_SHARED_PTR<testroot> c = rr_cast<testroot>(log_handler->client);
    double d1 = 0.0;
    EXPECT_NO_THROW(d1 = c->get_d1());
    EXPECT_EQ(d1, 12.345);

    log_handler->client.reset();
    c.reset();
    server_node->SetLogRecordHandler(RR_SHARED_PTR<LogRecordHandler>());
    log_handler->client_node.reset();

    client_setup.ReleaseNode();
    server_setup.ReleaseNode();
    long_name_setup.ReleaseNode();
    client_node->Shutdown();
    server_node->Shutdown();
    long_name_node->Shutdown();
#endif
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
