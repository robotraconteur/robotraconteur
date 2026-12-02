// Regression test: ServerContext_MonitorObjectSkel::MonitorExit waited for the monitor thread by
// calling Set() in a tight loop, so a node thread pool thread used a full CPU for as long as the service's
// RobotRaconteurMonitorExit took. The test makes RobotRaconteurMonitorExit take a second and checks that the process
// does not burn a CPU second meanwhile.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/thread.hpp>
#ifdef BOOST_WINDOWS
#include <windows.h>
#else
#include <time.h>
#endif

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> monitor_spin_make_node(const std::string& name)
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

class slow_exit_monitor_impl : public testroot3_impl, public virtual IRobotRaconteurMonitorObject
{
  public:
    boost::mutex m;
    RR_OVIRTUAL void RobotRaconteurMonitorEnter() RR_OVERRIDE { m.lock(); }
    RR_OVIRTUAL void RobotRaconteurMonitorEnter(int32_t timeout) RR_OVERRIDE
    {
        RR_UNUSED(timeout);
        m.lock();
    }
    RR_OVIRTUAL void RobotRaconteurMonitorExit() RR_OVERRIDE
    {
        boost::this_thread::sleep(boost::posix_time::milliseconds(1000));
        m.unlock();
    }
};

double monitor_spin_cpu_seconds()
{
#ifdef BOOST_WINDOWS
    FILETIME creation_time, exit_time, kernel_time, user_time;
    if (!GetProcessTimes(GetCurrentProcess(), &creation_time, &exit_time, &kernel_time, &user_time))
        return 0;
    ULARGE_INTEGER k, u;
    k.LowPart = kernel_time.dwLowDateTime;
    k.HighPart = kernel_time.dwHighDateTime;
    u.LowPart = user_time.dwLowDateTime;
    u.HighPart = user_time.dwHighDateTime;
    // 100 ns units
    return static_cast<double>(k.QuadPart + u.QuadPart) * 1e-7;
#else
    struct timespec ts = {};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1e-9;
#endif
}
} // namespace

TEST(RobotRaconteurService, MonitorExitDoesNotSpin)
{
    const std::string server_nodename = "monitor_exit_spin_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = monitor_spin_make_node(server_nodename);
    server_node->RegisterService("monitor_exit_spin", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<slow_exit_monitor_impl>());

    RR_SHARED_PTR<RobotRaconteurNode> client_node = monitor_spin_make_node("");
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(
        client_node->ConnectService("rr+intra:///?nodename=" + server_nodename + "&service=monitor_exit_spin"));

    client_node->MonitorEnter(c, 10000);
    double cpu0 = monitor_spin_cpu_seconds();
    client_node->MonitorExit(c);
    double cpu = monitor_spin_cpu_seconds() - cpu0;
    EXPECT_LT(cpu, 0.5) << "MonitorExit used " << cpu << " s of CPU while the service's monitor exit slept 1 s";

    client_node->Shutdown();
    server_node->Shutdown();
}
