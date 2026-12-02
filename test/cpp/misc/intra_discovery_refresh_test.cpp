// Regression test: Discovery drops a node whose URLs were not refreshed for 60 s. IntraTransport does not
// announce periodically, so an intra node with no service changes left the discovery cache after 60 s, and
// subscriptions created afterwards never found it. Discovery now asks the transport again for nodes about to expire.
// The test has to wait past the 60 s expiry.

#include <gtest/gtest.h>

#include <boost/thread.hpp>

#include <RobotRaconteur.h>

using namespace RobotRaconteur;

namespace
{
RR_SHARED_PTR<RobotRaconteurNode> intra_refresh_make_node(const std::string& name)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    if (!name.empty())
        node->SetNodeName(name);
    RR_SHARED_PTR<IntraTransport> t = RR_MAKE_SHARED<IntraTransport>(node);
    node->RegisterTransport(t);
    t->StartServer();
    return node;
}

bool intra_refresh_detected(const RR_SHARED_PTR<RobotRaconteurNode>& node, const NodeID& id)
{
    std::vector<NodeDiscoveryInfo> nodes = node->GetDetectedNodes();
    for (size_t i = 0; i < nodes.size(); i++)
    {
        if (nodes[i].NodeID == id)
            return true;
    }
    return false;
}
} // namespace

TEST(RobotRaconteurDiscovery, IntraNodeStaysDetectedPastExpiry)
{
    RR_SHARED_PTR<RobotRaconteurNode> server_node = intra_refresh_make_node("intra_discovery_refresh_server");
    RR_SHARED_PTR<RobotRaconteurNode> client_node = intra_refresh_make_node("");
    NodeID server_id = server_node->NodeID();

    std::vector<std::string> schemes;
    schemes.push_back("rr+intra");
    client_node->UpdateDetectedNodes(schemes);
    ASSERT_TRUE(intra_refresh_detected(client_node, server_id));

    // No service changes on the server: nothing announces it again. Past the 60 s expiry it must still be detected
    boost::this_thread::sleep(boost::posix_time::seconds(70));
    EXPECT_TRUE(intra_refresh_detected(client_node, server_id))
        << "intra node dropped from the discovery cache after 60 s";

    client_node->Shutdown();
    server_node->Shutdown();
}
