// Regression test: TcpConnector attaches every connect candidate with the same client endpoint. When a
// losing candidate closed after the winner was registered, TcpTransport::erase_transport reported the winner's
// endpoint as closed, so the client saw a false TransportConnectionClosed (and subscriptions reconnected).

#include <gtest/gtest.h>

#include <boost/atomic.hpp>
#include <boost/lexical_cast.hpp>

#include <RobotRaconteur.h>
#include <RobotRaconteur/RobotRaconteurServiceIndex.h>

using namespace RobotRaconteur;

namespace
{
// Exposes erase_transport, which the connection close path calls
class EraseLoserTcpTransport : public TcpTransport
{
  public:
    EraseLoserTcpTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node) : TcpTransport(node) {}
    void EraseForTest(const RR_SHARED_PTR<ITransportConnection>& c) { erase_transport(c); }
};

// Stands in for a losing connect candidate: same local endpoint as the registered connection
class LoserConnection : public ITransportConnection
{
  public:
    uint32_t ep;
    RR_WEAK_PTR<RobotRaconteurNode> node;
    LoserConnection(uint32_t ep, const RR_SHARED_PTR<RobotRaconteurNode>& node) : ep(ep), node(node) {}
    RR_OVIRTUAL void SendMessage(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE { RR_UNUSED(m); }
    RR_OVIRTUAL void AsyncSendMessage(
        const RR_INTRUSIVE_PTR<Message>& m,
        const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler) RR_OVERRIDE
    {
        RR_UNUSED(m);
        RR_UNUSED(handler);
    }
    RR_OVIRTUAL void Close() RR_OVERRIDE {}
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE { RR_UNUSED(endpoint); }
    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE { return ep; }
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

struct closed_listener
{
    boost::atomic<bool> closed;
    closed_listener() : closed(false) {}
    void handler(const RR_SHARED_PTR<ClientContext>& ctx, ClientServiceListenerEventType ev,
                 const RR_SHARED_PTR<void>& param)
    {
        RR_UNUSED(ctx);
        RR_UNUSED(param);
        if (ev == ClientServiceListenerEventType_TransportConnectionClosed)
            closed.store(true);
    }
};
} // namespace

TEST(TcpTransport, LosingCandidateCloseDoesNotCloseEndpoint)
{
    RR_SHARED_PTR<RobotRaconteurNode> server_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    server_node->Init();
    RR_SHARED_PTR<TcpTransport> server_tcp = RR_MAKE_SHARED<TcpTransport>(server_node);
    server_node->RegisterTransport(server_tcp);
    server_tcp->StartServer(0);
    int32_t port = server_tcp->GetListenPort();

    RR_SHARED_PTR<RobotRaconteurNode> client_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    client_node->Init();
    RR_SHARED_PTR<EraseLoserTcpTransport> client_tcp = RR_MAKE_SHARED<EraseLoserTcpTransport>(client_node);
    client_node->RegisterTransport(client_tcp);

    closed_listener listener;
    std::string url =
        "rr+tcp://127.0.0.1:" + boost::lexical_cast<std::string>(port) + "/?service=RobotRaconteurServiceIndex";
    RR_SHARED_PTR<RRObject> obj =
        client_node->ConnectService(url, "", RR_INTRUSIVE_PTR<RRMap<std::string, RRValue> >(),
                                    boost::bind(&closed_listener::handler, &listener, RR_BOOST_PLACEHOLDERS(_1),
                                                RR_BOOST_PLACEHOLDERS(_2), RR_BOOST_PLACEHOLDERS(_3)));
    RR_SHARED_PTR<RobotRaconteurServiceIndex::ServiceIndex> c = rr_cast<RobotRaconteurServiceIndex::ServiceIndex>(obj);
    ASSERT_NO_THROW(c->GetLocalNodeServices());

    // A losing candidate with the same local endpoint closes
    uint32_t ep = rr_cast<ServiceStub>(obj)->GetContext()->GetLocalEndpoint();
    client_tcp->EraseForTest(RR_MAKE_SHARED<LoserConnection>(ep, client_node));
    boost::this_thread::sleep(boost::posix_time::milliseconds(500));

    EXPECT_FALSE(listener.closed.load()) << "closing a losing candidate reported the winner's endpoint closed";
    EXPECT_NO_THROW(c->GetLocalNodeServices());

    client_node->Shutdown();
    server_node->Shutdown();
}
