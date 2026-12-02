// Regression test: RegisterService ran the service object's RRServiceObjectInit, and CloseService and
// Shutdown ran ServerContext::Close() (service listeners, object destructors), while holding the node's
// services_lock. A callback that called back into the node (GetRegisteredServiceNames, GetService, ...) deadlocked.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

#include <algorithm>
#include <cstdlib>

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;

namespace
{
// Calls into the node from RRServiceObjectInit
class services_lock_root : public testroot3_impl, public virtual IRRServiceObject
{
  public:
    RR_WEAK_PTR<RobotRaconteurNode> node;
    boost::atomic<int> init_names;
    services_lock_root(const RR_SHARED_PTR<RobotRaconteurNode>& n) : node(n), init_names(-1) {}
    RR_OVIRTUAL void RRServiceObjectInit(RR_WEAK_PTR<ServerContext> context,
                                         const std::string& service_path) RR_OVERRIDE
    {
        RR_UNUSED(context);
        RR_UNUSED(service_path);
        RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
        if (n)
            init_names.store(static_cast<int>(n->GetRegisteredServiceNames().size()));
    }
};

// Calls into the node from the ServiceClosed listener
struct closed_listener
{
    RR_WEAK_PTR<RobotRaconteurNode> node;
    boost::atomic<int> closed_names;
    boost::atomic<bool> closed_listed;
    std::string closed_name;
    closed_listener() : closed_names(-1), closed_listed(false) {}
    void handler(const RR_SHARED_PTR<ServerContext>& c, ServerServiceListenerEventType ev, const RR_SHARED_PTR<void>& p)
    {
        RR_UNUSED(c);
        RR_UNUSED(p);
        if (ev != ServerServiceListenerEventType_ServiceClosed)
            return;
        RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
        if (n)
        {
            std::vector<std::string> names = n->GetRegisteredServiceNames();
            closed_listed.store(std::find(names.begin(), names.end(), closed_name) != names.end());
            closed_names.store(static_cast<int>(names.size()));
        }
    }
};

// Run f on another thread; a deadlock leaves it blocked, so end the process instead of hanging the test run
void services_lock_run_bounded(const boost::function<void()>& f, const char* what)
{
    boost::thread t(f);
    if (!t.timed_join(boost::posix_time::seconds(10)))
    {
        ADD_FAILURE() << what << " deadlocked on services_lock";
        std::cerr << what << " deadlocked on services_lock" << std::endl;
        std::_Exit(1);
    }
}

void services_lock_register(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& name,
                            const RR_SHARED_PTR<RRObject>& obj, RR_SHARED_PTR<ServerContext>* ctx)
{
    *ctx = node->RegisterService(name, "com.robotraconteur.testing.TestService3", obj);
}
} // namespace

TEST(RobotRaconteurService, ServicesLockCallbacks)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, types)
    {
        node->RegisterServiceType(f);
    }

    // RegisterService: RRServiceObjectInit calls GetRegisteredServiceNames
    RR_SHARED_PTR<services_lock_root> root1 = RR_MAKE_SHARED<services_lock_root>(node);
    RR_SHARED_PTR<ServerContext> ctx1;
    services_lock_run_bounded(boost::bind(&services_lock_register, node, "lk4_a", root1, &ctx1), "RegisterService");
    ASSERT_TRUE(ctx1);
    EXPECT_GE(root1->init_names.load(), 0);

    // CloseService: the ServiceClosed listener calls GetRegisteredServiceNames
    closed_listener l1;
    l1.node = node;
    l1.closed_name = "lk4_a";
    ctx1->ServerServiceListener.connect(boost::bind(&closed_listener::handler, &l1, RR_BOOST_PLACEHOLDERS(_1),
                                                    RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
    services_lock_run_bounded(boost::bind(&RobotRaconteurNode::CloseService, node, "lk4_a"), "CloseService");
    EXPECT_GE(l1.closed_names.load(), 0) << "ServiceClosed listener did not run";
    EXPECT_FALSE(l1.closed_listed.load()) << "closed service still registered while its listeners run";

    // Shutdown: the same listener on another service
    RR_SHARED_PTR<services_lock_root> root2 = RR_MAKE_SHARED<services_lock_root>(node);
    RR_SHARED_PTR<ServerContext> ctx2;
    services_lock_run_bounded(boost::bind(&services_lock_register, node, "lk4_b", root2, &ctx2), "RegisterService");
    ASSERT_TRUE(ctx2);
    closed_listener l2;
    l2.node = node;
    l2.closed_name = "lk4_b";
    ctx2->ServerServiceListener.connect(boost::bind(&closed_listener::handler, &l2, RR_BOOST_PLACEHOLDERS(_1),
                                                    RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
    services_lock_run_bounded(boost::bind(&RobotRaconteurNode::Shutdown, node), "Shutdown");
    EXPECT_GE(l2.closed_names.load(), 0);
}
