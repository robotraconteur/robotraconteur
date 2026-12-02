// Regression test: ServiceSkel::Init caught every exception (including one thrown by the service
// object's RRServiceObjectInit) and only logged it, so RegisterService succeeded and the half-initialized skel was
// served. The error must reach the caller, and the current service path must not be left set on the thread.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
class init_error_testroot3_impl : public testroot3_impl, public virtual IRRServiceObject
{
  public:
    RR_OVIRTUAL void RRServiceObjectInit(RR_WEAK_PTR<ServerContext> context,
                                         const std::string& service_path) RR_OVERRIDE
    {
        RR_UNUSED(context);
        RR_UNUSED(service_path);
        throw InvalidOperationException("RRServiceObjectInit failed");
    }
};
} // namespace

TEST(RobotRaconteurService, SkelInitErrorReachesRegisterService)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, types)
    {
        node->RegisterServiceType(f);
    }

    EXPECT_THROW(node->RegisterService("skel_init_error", "com.robotraconteur.testing.TestService3",
                                       RR_MAKE_SHARED<init_error_testroot3_impl>()),
                 InvalidOperationException);
    EXPECT_ANY_THROW(ServerContext::GetCurrentServicePath());

    node->Shutdown();
}
