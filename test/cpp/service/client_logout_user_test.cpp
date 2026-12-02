// Regression test: ClientContext::LogoutUser took m_Authentication_lock and then called
// GetAuthenticatedUsername(), which takes the same non-recursive mutex, so every call deadlocked the calling thread.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/thread.hpp>
#include <cstdlib>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> logout_make_node(const std::string& name)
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

void logout_call(const RR_SHARED_PTR<ClientContext>& ctx, std::string* result)
{
    try
    {
        *result = ctx->LogoutUser();
    }
    catch (std::exception& exp)
    {
        *result = std::string("exception: ") + exp.what();
    }
}
} // namespace

TEST(RobotRaconteurService, ClientLogoutUser)
{
    const std::string server_nodename = "client_logout_user_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = logout_make_node(server_nodename);
    std::map<std::string, std::string> policies;
    policies.insert(std::make_pair("requirevaliduser", "true"));
    RR_SHARED_PTR<ServiceSecurityPolicy> security = RR_MAKE_SHARED<ServiceSecurityPolicy>(
        RR_MAKE_SHARED<PasswordFileUserAuthenticator>("testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"),
        policies);
    server_node->RegisterService("client_logout_user", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<testroot3_impl>(), security);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = logout_make_node("");
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred = AllocateEmptyRRMap<std::string, RRValue>();
    cred->insert(std::make_pair("password", stringToRRArray("testpass1")));
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(client_node->ConnectService(
        "rr+intra:///?nodename=" + server_nodename + "&service=client_logout_user", "testuser1", cred));
    RR_SHARED_PTR<ClientContext> ctx = rr_cast<ServiceStub>(c)->GetContext();
    ASSERT_EQ(ctx->GetAuthenticatedUsername(), "testuser1");

    std::string result;
    boost::thread th(boost::bind(&logout_call, ctx, &result));
    if (!th.try_join_for(boost::chrono::seconds(10)))
    {
        ADD_FAILURE() << "LogoutUser did not return";
        // The thread is stuck on a mutex; the process cannot shut down cleanly
        std::_Exit(1);
    }
    EXPECT_EQ(result, "OK");
    EXPECT_EQ(ctx->GetAuthenticatedUsername(), "");
    // The service requires a valid user, so requests fail after logging out
    EXPECT_ANY_THROW(c->get_readme());

    client_node->Shutdown();
    server_node->Shutdown();
}
