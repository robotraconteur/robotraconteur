// Regression test: ServiceSubscriptionManager::AddSubscription and Init created and started a new
// subscription before inserting it into the name map; for a name that already existed the insert kept the old
// entry, so the new subscription kept running (and connected) with nothing able to close it.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/thread.hpp>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> dup_sub_make_node(const std::string& name)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    if (!name.empty())
        node->SetNodeName(name);
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, types)
    {
        node->RegisterServiceType(f);
    }
    RR_SHARED_PTR<IntraTransport> t = RR_MAKE_SHARED<IntraTransport>(node);
    node->RegisterTransport(t);
    t->StartServer();
    return node;
}

void dup_sub_listener(boost::atomic<int>* connected, const RR_SHARED_PTR<ServerContext>&,
                      ServerServiceListenerEventType ev, const RR_SHARED_PTR<void>&)
{
    if (ev == ServerServiceListenerEventType_ClientConnected)
        (*connected)++;
}
} // namespace

TEST(RobotRaconteurSubscription, ManagerDuplicateNameDoesNotLeak)
{
    const std::string server_nodename = "subscription_manager_duplicate_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = dup_sub_make_node(server_nodename);
    RR_SHARED_PTR<ServerContext> ctx = server_node->RegisterService(
        "dup_sub", "com.robotraconteur.testing.TestService3", RR_MAKE_SHARED<testroot3_impl>());
    boost::atomic<int> connected(0);
    ctx->ServerServiceListener.connect(boost::bind(&dup_sub_listener, &connected, RR_BOOST_PLACEHOLDERS(_1),
                                                   RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));

    RR_SHARED_PTR<RobotRaconteurNode> client_node = dup_sub_make_node("");
    {
        ServiceSubscriptionManager manager(client_node);
        std::vector<std::string> urls;
        urls.push_back("rr+intra:///?nodename=" + server_nodename + "&service=dup_sub");
        ServiceSubscriptionManagerDetails d("sub1", ServiceSubscriptionManager_CONNECTION_METHOD_URL, urls);
        manager.AddSubscription(d);
        manager.AddSubscription(d);

        RR_SHARED_PTR<RRObject> c;
        ASSERT_TRUE(manager.GetSubscription("sub1")->TryGetDefaultClientWait(c, 5000));
        // Give a second subscription time to connect too
        boost::this_thread::sleep(boost::posix_time::milliseconds(1000));
        EXPECT_EQ(connected.load(), 1);
        manager.Close();
    }

    client_node->Shutdown();
    server_node->Shutdown();
}
