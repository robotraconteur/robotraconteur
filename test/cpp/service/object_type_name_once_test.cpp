// Regression test: RobotRaconteurNode::SpecialRequest passed an ObjectTypeName request for a client connection to
// MessageReceived and returned null, and the transport then passed the same message to MessageReceived again. The
// service resolved the object and replied twice. If the second pass ran after ReleaseServicePath, it registered the
// released object again.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;
using namespace com::robotraconteur::testing::TestService3;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> object_type_name_once_make_node(const std::string& name)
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

// get_o4() always fails, so no skel is cached and every pass over a request calls it
class object_type_name_once_root : public testroot3_impl
{
  public:
    boost::atomic<int> get_o4_count;
    object_type_name_once_root() : get_o4_count(0) {}
    RR_OVIRTUAL RR_SHARED_PTR<obj4> get_o4() RR_OVERRIDE
    {
        get_o4_count++;
        throw InvalidOperationException("o4 not available");
    }
};
} // namespace

TEST(RobotRaconteurService, ObjectTypeNameProcessedOnce)
{
    const std::string server_nodename = "object_type_name_once_server";
    RR_SHARED_PTR<RobotRaconteurNode> server_node = object_type_name_once_make_node(server_nodename);
    RR_SHARED_PTR<object_type_name_once_root> root = RR_MAKE_SHARED<object_type_name_once_root>();
    server_node->RegisterService("object_type_name_once", "com.robotraconteur.testing.TestService3", root);

    RR_SHARED_PTR<RobotRaconteurNode> client_node = object_type_name_once_make_node("");
    RR_SHARED_PTR<testroot3> c = rr_cast<testroot3>(
        client_node->ConnectService("rr+intra:///?nodename=" + server_nodename + "&service=object_type_name_once"));

    EXPECT_THROW(client_node->FindObjectType(c, "o4"), InvalidOperationException);

    // The second pass ran after the reply was sent. Give it time to show up
    for (int i = 0; i < 50 && root->get_o4_count.load() < 2; i++)
    {
        boost::this_thread::sleep(boost::posix_time::milliseconds(10));
    }
    EXPECT_EQ(root->get_o4_count.load(), 1);

    client_node->Shutdown();
    server_node->Shutdown();
}
