// Regression test: ServerContext::ClientLockOp kept the service-wide lock operation mutex held while a MonitorExit
// waited for the service object's RobotRaconteurMonitorExit, so every other client's lock or monitor request (and
// client removal) on the service waited for that user code. The test makes RobotRaconteurMonitorExit take two
// seconds and checks that an operation taking the same mutex completes meanwhile.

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
RR_SHARED_PTR<RobotRaconteurNode> monitor_lock_make_node(const std::string& name)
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

class slow_exit_monitor_lock_impl : public testroot3_impl, public virtual IRobotRaconteurMonitorObject
{
  public:
    boost::mutex m;
    boost::mutex flag_lock;
    boost::condition_variable flag_cv;
    bool in_exit;

    slow_exit_monitor_lock_impl() : in_exit(false) {}

    RR_OVIRTUAL void RobotRaconteurMonitorEnter() RR_OVERRIDE { m.lock(); }
    RR_OVIRTUAL void RobotRaconteurMonitorEnter(int32_t timeout) RR_OVERRIDE
    {
        RR_UNUSED(timeout);
        m.lock();
    }
    RR_OVIRTUAL void RobotRaconteurMonitorExit() RR_OVERRIDE
    {
        {
            boost::mutex::scoped_lock lock(flag_lock);
            in_exit = true;
        }
        flag_cv.notify_all();
        boost::this_thread::sleep(boost::posix_time::milliseconds(2000));
        m.unlock();
    }

    bool wait_in_exit(int32_t timeout_ms)
    {
        boost::mutex::scoped_lock lock(flag_lock);
        boost::system_time t = boost::get_system_time() + boost::posix_time::milliseconds(timeout_ms);
        while (!in_exit)
        {
            if (!flag_cv.timed_wait(lock, t))
                return in_exit;
        }
        return true;
    }
};

// The client side of a monitor lock belongs to the thread that entered it, so enter and exit on this thread
void monitor_lock_exit_thread(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<testroot3>& c)
{
    try
    {
        node->MonitorEnter(c, 10000);
        node->MonitorExit(c);
    }
    catch (std::exception&)
    {}
}
} // namespace

TEST(RobotRaconteurService, MonitorExitDoesNotBlockOtherLockOps)
{
    const std::string server_nodename = "monitor_exit_lock_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = monitor_lock_make_node(server_nodename);
    RR_SHARED_PTR<slow_exit_monitor_lock_impl> obj = RR_MAKE_SHARED<slow_exit_monitor_lock_impl>();
    server_node->RegisterService("monitor_exit_lock", "com.robotraconteur.testing.TestService3", obj);

    const std::string url = "rr+intra:///?nodename=" + server_nodename + "&service=monitor_exit_lock";
    RR_SHARED_PTR<RobotRaconteurNode> client_node1 = monitor_lock_make_node("");
    RR_SHARED_PTR<testroot3> c1 = rr_cast<testroot3>(client_node1->ConnectService(url));

    boost::thread exit_thread(boost::bind(&monitor_lock_exit_thread, client_node1, c1));
    bool in_exit = obj->wait_in_exit(10000);
    EXPECT_TRUE(in_exit);

    // ReleaseServicePath takes the lock operation mutex first and returns at once for a path that does not exist,
    // unless the first client's MonitorExit still holds that mutex
    if (in_exit)
    {
        RR_SHARED_PTR<ServerContext> context = server_node->GetService("monitor_exit_lock");
        boost::posix_time::ptime t0 = boost::posix_time::microsec_clock::universal_time();
        try
        {
            context->ReleaseServicePath("monitor_exit_lock.not_an_object");
        }
        catch (std::exception&)
        {}
        int64_t elapsed = (boost::posix_time::microsec_clock::universal_time() - t0).total_milliseconds();
        EXPECT_LT(elapsed, 1000) << "ReleaseServicePath waited " << elapsed << " ms for a client's monitor exit";
    }

    exit_thread.join();
    client_node1->Shutdown();
    server_node->Shutdown();
}
