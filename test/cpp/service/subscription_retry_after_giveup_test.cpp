// Regression test: ServiceSubscription stops retrying a service after 26 failed connects. It kept the
// client entry, so a later node update for the service (for example after the service was fixed and its node
// announced new service info) did not start a new connect either, and the subscription never connected again.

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
RR_SHARED_PTR<RobotRaconteurNode> retry_giveup_make_node(const std::string& name)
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

// Refuses every login until allow is set
class RetryGiveupAuthenticator : public UserAuthenticator
{
  public:
    boost::atomic<bool> allow;
    RR_SHARED_PTR<PasswordFileUserAuthenticator> auth;

    RetryGiveupAuthenticator()
        : allow(false),
          auth(RR_MAKE_SHARED<PasswordFileUserAuthenticator>("testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"))
    {}

    RR_OVIRTUAL RR_SHARED_PTR<AuthenticatedUser> AuthenticateUser(
        boost::string_ref username, const std::map<std::string, RR_INTRUSIVE_PTR<RRValue> >& credentials,
        const RR_SHARED_PTR<ServerContext>& context, const RR_SHARED_PTR<ITransportConnection>& transport) RR_OVERRIDE
    {
        if (!allow.load())
            throw AuthenticationException("Not yet");
        return auth->AuthenticateUser(username, credentials, context, transport);
    }
};

void retry_giveup_failed(boost::atomic<int>* count, const RR_SHARED_PTR<ServiceSubscription>&,
                         const ServiceSubscriptionClientID&, const std::vector<std::string>&,
                         const RR_SHARED_PTR<RobotRaconteurException>&)
{
    (*count)++;
}
} // namespace

TEST(RobotRaconteurSubscription, RetryAfterGivingUp)
{
    const std::string server_nodename = "subscription_retry_giveup_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = retry_giveup_make_node(server_nodename);
    RR_SHARED_PTR<RetryGiveupAuthenticator> auth = RR_MAKE_SHARED<RetryGiveupAuthenticator>();
    std::map<std::string, std::string> policies;
    policies.insert(std::make_pair("requirevaliduser", "true"));
    server_node->RegisterService("retry_giveup", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<testroot3_impl>(),
                                 RR_MAKE_SHARED<ServiceSecurityPolicy>(auth, policies));

    RR_SHARED_PTR<RobotRaconteurNode> client_node = retry_giveup_make_node("");
    RR_SHARED_PTR<ServiceSubscriptionFilter> filter = RR_MAKE_SHARED<ServiceSubscriptionFilter>();
    RR_SHARED_PTR<ServiceSubscriptionFilterNode> filter_node = RR_MAKE_SHARED<ServiceSubscriptionFilterNode>();
    filter_node->NodeName = server_nodename;
    filter_node->Username = "testuser1";
    filter_node->Credentials = AllocateEmptyRRMap<std::string, RRValue>();
    filter_node->Credentials->insert(std::make_pair("password", stringToRRArray("testpass1")));
    filter->Nodes.push_back(filter_node);
    filter->ServiceNames.push_back("retry_giveup");

    std::vector<std::string> service_types;
    service_types.push_back("com.robotraconteur.testing.TestService3.testroot3");
    RR_SHARED_PTR<ServiceSubscription> sub = client_node->SubscribeServiceByType(service_types, filter);
    sub->SetConnectRetryDelay(20);
    boost::atomic<int> failed(0);
    sub->AddClientConnectFailedListener(boost::bind(&retry_giveup_failed, &failed, RR_BOOST_PLACEHOLDERS(_1),
                                                    RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3),
                                                    RR_BOOST_PLACEHOLDERS(_4)));

    // Let the subscription fail until it gives up
    for (int i = 0; i < 200 && failed.load() < 27; i++)
    {
        boost::this_thread::sleep(boost::posix_time::milliseconds(50));
    }
    ASSERT_GE(failed.load(), 27);
    boost::this_thread::sleep(boost::posix_time::milliseconds(500));

    // The service is fixed and its node announces changed service info
    auth->allow.store(true);
    server_node->RegisterService("retry_giveup_change", "com.robotraconteur.testing.TestService3",
                                 RR_MAKE_SHARED<testroot3_impl>());

    RR_SHARED_PTR<RRObject> c;
    EXPECT_TRUE(sub->TryGetDefaultClientWait(c, 10000)) << "subscription did not reconnect after giving up";

    sub->Close();
    client_node->Shutdown();
    server_node->Shutdown();
}
