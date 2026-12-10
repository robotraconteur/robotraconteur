// The server stores the NodeID and NodeName the client reports in its connect message on the ServerEndpoint, for
// ServerEndpoint::GetCurrentRemoteNodeID / GetCurrentRemoteNodeName. Both connect paths (ConnectClient and
// ConnectClientCombined) are checked. A NodeName that SetNodeName would refuse is stored as ""

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include "ServiceTest2.h"
#include "robotraconteur_generated.h"

using namespace RobotRaconteur;
using namespace RobotRaconteurTest;

namespace
{
// Transport connection stand-in for calling SpecialRequest directly
class RemoteNodeTestTransportConnection : public ITransportConnection
{
  public:
    RR_WEAK_PTR<RobotRaconteurNode> node;
    RemoteNodeTestTransportConnection(const RR_SHARED_PTR<RobotRaconteurNode>& node) : node(node) {}
    RR_OVIRTUAL void SendMessage(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE
    {
        RR_UNUSED(m);
        throw ConnectionException("Not connected");
    }
    RR_OVIRTUAL void AsyncSendMessage(
        const RR_INTRUSIVE_PTR<Message>& m,
        const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler) RR_OVERRIDE
    {
        RR_UNUSED(m);
        RR_UNUSED(handler);
        throw ConnectionException("Not connected");
    }
    RR_OVIRTUAL void Close() RR_OVERRIDE {}
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE { RR_UNUSED(endpoint); }
    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL uint32_t GetRemoteEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL NodeID GetRemoteNodeID() RR_OVERRIDE { return NodeID::GetAny(); }
    RR_OVIRTUAL RR_SHARED_PTR<RobotRaconteurNode> GetNode() RR_OVERRIDE { return node.lock(); }
    RR_OVIRTUAL bool CheckCapabilityActive(uint32_t flag) RR_OVERRIDE
    {
        RR_UNUSED(flag);
        return false;
    }
    RR_OVIRTUAL RR_SHARED_PTR<Transport> GetTransport() RR_OVERRIDE { return RR_SHARED_PTR<Transport>(); }
};

// Keeps the last ServerEndpoint the node added as a client
class RecordingServerContext : public ServerContext
{
  public:
    RR_SHARED_PTR<ServerEndpoint> last_client;
    RecordingServerContext(const RR_SHARED_PTR<ServiceFactory>& f, const RR_SHARED_PTR<RobotRaconteurNode>& node)
        : ServerContext(f, node)
    {}
    RR_OVIRTUAL void AddClient(const RR_SHARED_PTR<ServerEndpoint>& cendpoint) RR_OVERRIDE
    {
        last_client = cendpoint;
        ServerContext::AddClient(cendpoint);
    }
};

RR_INTRUSIVE_PTR<Message> NewConnectMessage(MessageEntryType entry_type, const NodeID& sender_nodeid,
                                            const std::string& sender_nodename)
{
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->header = CreateMessageHeader();
    m->header->ReceiverNodeID = NodeID::GetAny();
    m->header->SenderNodeID = sender_nodeid;
    m->header->SenderNodeName = sender_nodename;
    m->header->SenderEndpoint = 1234;
    RR_INTRUSIVE_PTR<MessageEntry> e = CreateMessageEntry(entry_type, "");
    e->ServicePath = "server_endpoint_remote_node";
    e->AddElement("clientversion", stringToRRArray(ROBOTRACONTEUR_VERSION_TEXT));
    m->entries.push_back(e);
    return m;
}

class ServerEndpointRemoteNode : public testing::Test
{
  protected:
    RR_SHARED_PTR<RobotRaconteurNode> node;
    RR_SHARED_PTR<IntraTransport> transport;
    RR_SHARED_PTR<RecordingServerContext> context;

    RR_OVIRTUAL void SetUp() RR_OVERRIDE
    {
        node = RR_MAKE_SHARED<RobotRaconteurNode>();
        node->Init();
        std::vector<RR_SHARED_PTR<ServiceFactory> > types = ROBOTRACONTEUR_SERVICE_TYPES;
        BOOST_FOREACH (const RR_SHARED_PTR<ServiceFactory>& f, types)
        {
            node->RegisterServiceType(f);
        }
        transport = RR_MAKE_SHARED<IntraTransport>(node);
        node->RegisterTransport(transport);

        context = RR_MAKE_SHARED<RecordingServerContext>(
            node->GetServiceType("com.robotraconteur.testing.TestService3"), node);
        context->SetBaseObject("server_endpoint_remote_node", RR_MAKE_SHARED<testroot3_impl>(),
                               RR_SHARED_PTR<ServiceSecurityPolicy>());
        node->RegisterService(context);
    }

    RR_OVIRTUAL void TearDown() RR_OVERRIDE
    {
        context.reset();
        node->Shutdown();
    }

    // Connects a client with the given NodeName and returns the ServerEndpoint the node created for it
    RR_SHARED_PTR<ServerEndpoint> Connect(MessageEntryType entry_type, const NodeID& client_nodeid,
                                          const std::string& client_nodename)
    {
        context->last_client.reset();
        RR_SHARED_PTR<RemoteNodeTestTransportConnection> tc = RR_MAKE_SHARED<RemoteNodeTestTransportConnection>(node);
        RR_INTRUSIVE_PTR<Message> ret = node->SpecialRequest(
            NewConnectMessage(entry_type, client_nodeid, client_nodename), transport->TransportID, tc);
        EXPECT_TRUE(ret);
        if (!ret)
            return RR_SHARED_PTR<ServerEndpoint>();
        EXPECT_EQ(ret->entries.size(), 1u);
        if (ret->entries.size() != 1u)
            return RR_SHARED_PTR<ServerEndpoint>();
        EXPECT_EQ(ret->entries[0]->Error, MessageErrorType_None);
        EXPECT_TRUE(context->last_client);
        if (context->last_client)
        {
            EXPECT_EQ(ret->header->SenderEndpoint, context->last_client->GetLocalEndpoint());
        }
        return context->last_client;
    }
};
} // namespace

const MessageEntryType connect_entry_types[] = {MessageEntryType_ConnectClient, MessageEntryType_ConnectClientCombined};

TEST_F(ServerEndpointRemoteNode, NamedClient)
{
    BOOST_FOREACH (MessageEntryType entry_type, connect_entry_types)
    {
        SCOPED_TRACE(entry_type);
        NodeID client_nodeid = NodeID::NewUniqueID();
        RR_SHARED_PTR<ServerEndpoint> se = Connect(entry_type, client_nodeid, "server_endpoint_remote_node_client");
        ASSERT_TRUE(se);
        EXPECT_EQ(se->GetRemoteNodeID(), client_nodeid);
        EXPECT_EQ(se->GetRemoteNodeName(), "server_endpoint_remote_node_client");
    }
}

TEST_F(ServerEndpointRemoteNode, UnnamedClient)
{
    BOOST_FOREACH (MessageEntryType entry_type, connect_entry_types)
    {
        SCOPED_TRACE(entry_type);
        NodeID client_nodeid = NodeID::NewUniqueID();
        RR_SHARED_PTR<ServerEndpoint> se = Connect(entry_type, client_nodeid, "");
        ASSERT_TRUE(se);
        EXPECT_EQ(se->GetRemoteNodeID(), client_nodeid);
        EXPECT_EQ(se->GetRemoteNodeName(), "");
    }
}

// The client reports its NodeName and the server does not verify it. A name that SetNodeName would refuse must not
// reach the service; the client still connects
TEST_F(ServerEndpointRemoteNode, InvalidClientNodeName)
{
    std::vector<std::string> invalid_names;
    invalid_names.push_back("robot1\nFAKE LOG LINE");
    invalid_names.push_back("../../etc");
    invalid_names.push_back("1robot");
    invalid_names.push_back("robot 1");
    invalid_names.push_back("robot1\x01");
    invalid_names.push_back(std::string(1025, 'a'));

    BOOST_FOREACH (MessageEntryType entry_type, connect_entry_types)
    {
        SCOPED_TRACE(entry_type);
        BOOST_FOREACH (const std::string& name, invalid_names)
        {
            SCOPED_TRACE(name);
            RR_SHARED_PTR<ServerEndpoint> se = Connect(entry_type, NodeID::NewUniqueID(), name);
            ASSERT_TRUE(se);
            EXPECT_EQ(se->GetRemoteNodeName(), "");
        }
    }
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
