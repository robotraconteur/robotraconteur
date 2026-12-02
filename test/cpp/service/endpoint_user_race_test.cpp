// Regression test: ServerEndpoint::endpoint_authenticated_user was a plain shared_ptr written by
// AuthenticateUser (a ClientSessionOp) while every other request on the same connection copied it in
// ServerEndpoint::MessageReceived. Requests from one connection are dispatched concurrently, so a client that
// authenticates while it has other requests in flight raced the shared_ptr assignment against the copy. This test
// does that; it passes either way in a normal build, and ThreadSanitizer reports the race before the fix.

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
RR_SHARED_PTR<RobotRaconteurNode> endpoint_user_race_make_node(const std::string& name)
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

void endpoint_user_race_read(const RR_SHARED_PTR<testroot3>& c, int n, boost::atomic<int>* errors)
{
    for (int i = 0; i < n; i++)
    {
        try
        {
            c->get_readme();
        }
        catch (std::exception&)
        {
            (*errors)++;
        }
    }
}
} // namespace

TEST(RobotRaconteurService, EndpointAuthenticatedUserRace)
{
    const std::string server_nodename = "endpoint_user_race_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = endpoint_user_race_make_node(server_nodename);
    std::map<std::string, std::string> policies;
    policies.insert(std::make_pair("requirevaliduser", "true"));
    RR_SHARED_PTR<ServiceSecurityPolicy> security = RR_MAKE_SHARED<ServiceSecurityPolicy>(
        RR_MAKE_SHARED<PasswordFileUserAuthenticator>("testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"),
        policies);
    server_node->RegisterService("endpoint_user_race", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<testroot3_impl>(), security);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = endpoint_user_race_make_node("");
    RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> > cred = AllocateEmptyRRMap<std::string, RRValue>();
    cred->insert(std::make_pair("password", stringToRRArray("testpass1")));
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(client_node->ConnectService(
        "rr+intra:///?nodename=" + server_nodename + "&service=endpoint_user_race", "testuser1", cred));

    boost::atomic<int> errors(0);
    boost::thread_group readers;
    for (int i = 0; i < 4; i++)
    {
        readers.create_thread(boost::bind(&endpoint_user_race_read, c, 100, &errors));
    }
    // Re-authenticating the same connection replaces the endpoint's user while the reads are in flight
    for (int i = 0; i < 50; i++)
    {
        ASSERT_NO_THROW(rr_cast<ServiceStub>(c)->GetContext()->AuthenticateUser("testuser1", cred));
    }
    readers.join_all();
    EXPECT_EQ(errors.load(), 0);

    client_node->Shutdown();
    server_node->Shutdown();
}
