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

// Counts the warnings for a transport server started before the transport was registered
class TransportNotRegisteredLogHandler : public LogRecordHandler
{
  public:
    boost::mutex this_lock;
    int warning_count;

    TransportNotRegisteredLogHandler() : warning_count(0) {}

    RR_OVIRTUAL void HandleLogRecord(const RRLogRecord& record) RR_OVERRIDE
    {
        if (record.Level == RobotRaconteur_LogLevel_Warning &&
            record.Message.find("before the transport was registered") != std::string::npos)
        {
            boost::mutex::scoped_lock lock(this_lock);
            warning_count++;
        }
    }

    int WarningCount()
    {
        boost::mutex::scoped_lock lock(this_lock);
        return warning_count;
    }
};

// A transport server that accepted a client before RegisterTransport created a server endpoint without a transport.
// The connection handshake succeeded, but no reply could be sent on that endpoint, so every request on the
// connection timed out. The node now refuses the connection until the transport is registered, and StartServer
// warns about the order
TEST(RobotRaconteurService, TransportNotRegisteredConnect)
{
    const std::string server_nodename = "transport_not_registered_connect_server";
    const std::string url = "rr+intra:///?nodename=" + server_nodename + "&service=RobotRaconteurTestService";

    RR_SHARED_PTR<RobotRaconteurNode> client_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    client_node->Init();
    RobotRaconteurNodeSetup client_setup(client_node, ROBOTRACONTEUR_SERVICE_TYPES, "", 0,
                                         RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT);
    // Fail in a few seconds instead of the default 15 if a reply is lost
    client_node->SetRequestTimeout(3000);

    RR_SHARED_PTR<RobotRaconteurNode> server_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    server_node->Init();
    RR_SHARED_PTR<TransportNotRegisteredLogHandler> log_handler = RR_MAKE_SHARED<TransportNotRegisteredLogHandler>();
    server_node->SetLogRecordHandler(log_handler);
    server_node->SetNodeName(server_nodename);
    std::vector<RR_SHARED_PTR<ServiceFactory> > server_service_types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, server_service_types)
    {
        server_node->RegisterServiceType(f);
    }
    RR_SHARED_PTR<RobotRaconteurTest_testroot> service_obj =
        RR_MAKE_SHARED<RobotRaconteurTest_testroot>(RR_SHARED_PTR<TcpTransport>());
    server_node->RegisterService("RobotRaconteurTestService", "com.robotraconteur.testing.TestService1", service_obj);

    // Server started before RegisterTransport
    RR_SHARED_PTR<IntraTransport> server_transport = RR_MAKE_SHARED<IntraTransport>(server_node);
    server_transport->StartServer();
#ifndef ROBOTRACONTEUR_DISABLE_LOGGING
    EXPECT_EQ(log_handler->WarningCount(), 1);
#endif

    // The connection must be refused instead of returning a client that never gets replies
    RR_SHARED_PTR<RRObject> obj;
    EXPECT_THROW(obj = client_node->ConnectService(url), ConnectionException);
    if (obj)
    {
        RR_SHARED_PTR<testroot> c = rr_cast<testroot>(obj);
        EXPECT_NO_THROW(c->get_d1()) << "Client connected before RegisterTransport does not get replies";
        EXPECT_NO_THROW(client_node->DisconnectService(obj));
        obj.reset();
    }

    // Once the transport is registered, clients connect and get replies
    server_node->RegisterTransport(server_transport);
    ASSERT_NO_THROW(obj = client_node->ConnectService(url));
    RR_SHARED_PTR<testroot> c = rr_cast<testroot>(obj);
    double d1 = 0.0;
    EXPECT_NO_THROW(d1 = c->get_d1());
    EXPECT_EQ(d1, 12.345);
    EXPECT_NO_THROW(client_node->DisconnectService(obj));
    c.reset();
    obj.reset();

    server_node->SetLogRecordHandler(RR_SHARED_PTR<LogRecordHandler>());
    client_setup.ReleaseNode();
    client_node->Shutdown();
    server_node->Shutdown();
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
