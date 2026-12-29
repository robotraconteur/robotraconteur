// Regression test: GetObjectSkel held the parent skel's objectlock_lock while ServerContext_ObjectLock::
// AddSkel took the lock's skels_lock, and ReleaseLock takes skels_lock and then each skel's objectlock_lock. A client
// releasing an object lock while another first accesses a sub-object under it could deadlock the service. This test
// takes both paths once; it passes either way in a normal build, and ThreadSanitizer reports the lock-order inversion
// before the fix.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> objectlock_order_make_node(const std::string& name)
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

// Counts the ServicePathReleased events of a client. The event is sent after the released stubs are removed
class objectlock_order_release_waiter
{
  public:
    objectlock_order_release_waiter() : count(0) {}

    void handler(const RR_SHARED_PTR<ClientContext>&, ClientServiceListenerEventType ev, const RR_SHARED_PTR<void>&)
    {
        if (ev != ClientServiceListenerEventType_ServicePathReleased)
            return;
        boost::mutex::scoped_lock lock(this_lock);
        count++;
        cond.notify_all();
    }

    bool wait_for_count(int expected)
    {
        boost::system_time deadline = boost::get_system_time() + boost::posix_time::seconds(30);
        boost::mutex::scoped_lock lock(this_lock);
        while (count < expected)
        {
            if (!cond.timed_wait(lock, deadline))
                return count >= expected;
        }
        return true;
    }

  private:
    boost::mutex this_lock;
    boost::condition_variable cond;
    int count;
};
} // namespace

TEST(RobotRaconteurService, ObjectLockSubObjectSkelOrder)
{
    const std::string server_nodename = "objectlock_skel_order_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = objectlock_order_make_node(server_nodename);
    // Object locks need an authenticated user (same test user as the RobotRaconteurTestService_auth service)
    std::map<std::string, std::string> policies;
    policies.insert(std::make_pair("requirevaliduser", "true"));
    policies.insert(std::make_pair("allowobjectlock", "true"));
    RR_SHARED_PTR<ServiceSecurityPolicy> security = RR_MAKE_SHARED<ServiceSecurityPolicy>(
        RR_MAKE_SHARED<PasswordFileUserAuthenticator>("testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"),
        policies);
    server_node->RegisterService("objectlock_order", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<testroot3_impl>(), security);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = objectlock_order_make_node("");
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred = AllocateEmptyRRMap<std::string, RRValue>();
    cred->insert(std::make_pair("password", stringToRRArray("testpass1")));
    RR_SHARED_PTR<objectlock_order_release_waiter> release_waiter = RR_MAKE_SHARED<objectlock_order_release_waiter>();
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(client_node->ConnectService(
        "rr+intra:///?nodename=" + server_nodename + "&service=objectlock_order", "testuser1", cred,
        boost::bind(&objectlock_order_release_waiter::handler, release_waiter, RR_BOOST_PLACEHOLDERS(_1),
                    RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3))));

    for (int i = 0; i < 3; i++)
    {
        // Lock the root, create a sub-object skel under the lock (GetObjectSkel + AddSkel), release (ReleaseLock)
        ASSERT_NO_THROW(client_node->RequestObjectLock(c, RobotRaconteurObjectLockFlags_CLIENT_LOCK));
        RR_SHARED_PTR<obj4> o4;
        ASSERT_NO_THROW(o4 = c->get_o4());
        ASSERT_TRUE(o4);
        ASSERT_NO_THROW(client_node->ReleaseObjectLock(c));
        // Replace the sub-object so the next pass creates its skel again
        server_node->GetService("objectlock_order")->ReleaseServicePath("objectlock_order.o4");
        // The client removes its stub asynchronously. Until then get_o4() returns the old stub without asking the
        // server, and the next pass would not create a skel
        ASSERT_TRUE(release_waiter->wait_for_count(i + 1));
    }

    client_node->Shutdown();
    server_node->Shutdown();
}
