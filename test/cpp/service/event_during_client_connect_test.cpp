// Regression test: a service event or service path release sent while a client was connecting removed the client. The
// client is added to the service before the transport registers its connection, so the connection check in SendEvent
// failed. The connect still completed, and the next request failed with ConnectionException. The ClientConnected
// listener runs in that window.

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
const char* event_connect_service = "event_connect_service";

enum send_type
{
    send_nothing,
    send_event,
    send_release_path,
    send_release_path_endpoints
};

struct event_connect_listener
{
    RR_SHARED_PTR<RobotRaconteurTest_testroot> obj;
    send_type type;
    boost::atomic<int> connected;
    boost::atomic<int> disconnected;
    boost::atomic<int> sent;

    event_connect_listener() : type(send_nothing), connected(0), disconnected(0), sent(0) {}

    void handler(const RR_SHARED_PTR<ServerContext>& c, ServerServiceListenerEventType ev, const RR_SHARED_PTR<void>& p)
    {
        if (ev == ServerServiceListenerEventType_ClientDisconnected)
        {
            disconnected++;
        }
        if (ev != ServerServiceListenerEventType_ClientConnected)
            return;
        connected++;
        if (type == send_nothing)
            return;
        std::string path = std::string(event_connect_service) + ".o1";
        if (type == send_event)
        {
            obj->get_ev1()();
        }
        else if (type == send_release_path)
        {
            c->ReleaseServicePath(path);
        }
        else
        {
            std::vector<uint32_t> endpoints;
            endpoints.push_back(*RR_STATIC_POINTER_CAST<uint32_t>(p));
            c->ReleaseServicePath(path, endpoints);
        }
        // Not reached if ReleaseServicePath throws
        sent++;
    }
};

struct event_connect_nodes
{
    // Declared before the server, so it outlives the service that calls it
    event_connect_listener listener;
    TestServerNodeConfig server;
    RR_SHARED_PTR<RobotRaconteurNode> client_node;
    RR_SHARED_PTR<ClientNodeSetup> client_setup;

    event_connect_nodes() : server("event_during_client_connect_server")
    {
        listener.obj = RR_MAKE_SHARED<RobotRaconteurTest_testroot>(server.server->GetTcpTransport());
        RR_SHARED_PTR<ServerContext> c = server.node->RegisterService(
            event_connect_service, "com.robotraconteur.testing.TestService1", listener.obj);
        c->ServerServiceListener.connect(boost::bind(&event_connect_listener::handler, &listener,
                                                     RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2),
                                                     RR_BOOST_PLACEHOLDERS(_3)));

        client_node = RR_MAKE_SHARED<RobotRaconteurNode>();
        client_node->Init();
        client_setup = RR_MAKE_SHARED<ClientNodeSetup>(client_node, ROBOTRACONTEUR_SERVICE_TYPES);
    }

    RR_SHARED_PTR<testroot> connect()
    {
        return rr_cast<testroot>(client_node->ConnectService(server.GetServiceURL(event_connect_service)));
    }
};
} // namespace

TEST(RobotRaconteurService, EventDuringClientConnect)
{
    event_connect_nodes n;
    send_type types[] = {send_event, send_release_path, send_release_path_endpoints};
    for (int i = 0; i < 3; i++)
    {
        SCOPED_TRACE(i);
        n.listener.type = types[i];
        RR_SHARED_PTR<testroot> c = n.connect();
        EXPECT_EQ(n.listener.connected.load(), i + 1);
        EXPECT_EQ(n.listener.sent.load(), i + 1);
        EXPECT_EQ(n.listener.disconnected.load(), i) << "the server removed the client while it was connecting";
        EXPECT_NO_THROW(EXPECT_EQ(c->func3(1.0, 2.0), 3.0));
        // The next client's listener releases the path of o1, which must be in use
        EXPECT_NO_THROW(c->get_o1());
        n.client_node->DisconnectService(c);
        EXPECT_EQ(n.listener.disconnected.load(), i + 1);
    }
}

// Events sent to a client whose connection is lost are ignored, and the periodic cleanup removes the client
TEST(RobotRaconteurService, EventToLostClient)
{
    event_connect_nodes n;
    RR_SHARED_PTR<testroot> c = n.connect();
    EXPECT_EQ(c->func3(1.0, 2.0), 3.0);
    RR_SHARED_PTR<ITransportConnection> tc = rr_cast<ServiceStub>(c)->GetContext()->GetTransportConnection();
    ASSERT_TRUE(tc);
    tc->Close();

    // An endpoint without a connection is removed after 10 s, and the cleanup runs every 5 s
    for (int i = 0; i < 300 && n.listener.disconnected.load() == 0; i++)
    {
        boost::this_thread::sleep(boost::posix_time::milliseconds(100));
        EXPECT_NO_THROW(n.listener.obj->get_ev1()());
    }
    EXPECT_EQ(n.listener.disconnected.load(), 1);
}

namespace
{
void send_events(const RR_SHARED_PTR<RobotRaconteurTest_testroot>& obj, const boost::atomic<bool>* run)
{
    while (run->load())
    {
        obj->get_ev1()();
        boost::this_thread::sleep(boost::posix_time::microseconds(50));
    }
}

void connect_clients(event_connect_nodes* n, int count, boost::atomic<int>* failed)
{
    for (int i = 0; i < count; i++)
    {
        try
        {
            RR_SHARED_PTR<testroot> c = n->connect();
            c->func3(1.0, 2.0);
            n->client_node->DisconnectService(c);
        }
        catch (std::exception& e)
        {
            // A connect can time out on a loaded machine. That is not the error this test is for
            if (std::string(e.what()).find("Connection timed out") != std::string::npos)
            {
                continue;
            }
            if ((*failed)++ == 0)
            {
                ADD_FAILURE() << "connect " << i << ": " << e.what();
            }
        }
    }
}
} // namespace

// Events sent right behind the connect reply were read by the client before it processed the reply. The endpoints
// omitted from the message were then filled in as zero, and TcpTransport rejected it with an InvalidEndpoint error,
// which made the server remove the client. Depends on timing, so connect many times from several threads
TEST(RobotRaconteurService, EventsWhileClientsConnect)
{
    event_connect_nodes n;
    boost::atomic<bool> run(true);
    boost::atomic<int> failed(0);
    boost::thread event_thread(boost::bind(&send_events, n.listener.obj, &run));
    boost::thread_group clients;
    for (int i = 0; i < 16; i++)
    {
        clients.create_thread(boost::bind(&connect_clients, &n, 250, &failed));
    }
    clients.join_all();
    run.store(false);
    event_thread.join();
    EXPECT_EQ(failed.load(), 0);
}
