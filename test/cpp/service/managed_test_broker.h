// Minimal in-process broker for ManagedTransport tests.
//
// This is a test fixture, not the robotraconteur-managed-broker library. It implements the broker side of
// the managed transport protocol (control handshake, RequestTransportConnection, QueryNodes,
// ServicesChanged, IncomingTransportConnection, GetLocalNodeServices, CloseConnections) and the
// direct and broker (proxied) data modes, with knobs to exercise the member's edge cases.

#pragma once

#include <RobotRaconteur.h>
#include "../../../RobotRaconteurCore/src/ManagedTransport_private.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <boost/asio/bind_executor.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/strand.hpp>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace RobotRaconteur
{
namespace test
{

namespace mtu = RobotRaconteur::detail::ManagedTransportUtil;
typedef RobotRaconteur::detail::ManagedTransport_socket mt_socket;
typedef RobotRaconteur::detail::ManagedTransport_acceptor mt_acceptor;
typedef RobotRaconteur::detail::ManagedSocket mt_managed_socket;

struct TestBrokerPolicy
{
    std::string token;
    bool require_same_uid = true;
    // "", "direct" or "relay"
    std::string force_mode;
    bool close_direct_on_broker_loss = false;
    bool exclusive = false;
    bool attest_verified = true;
    // Direct mode answers with an address nobody listens on (fallback test)
    bool bogus_direct_address = false;
    // If not empty, direct mode answers with this address without telling the target
    std::string direct_address_override;
    // If not empty, assign NodeNames "<prefix><n>" to members that do not request one
    std::string assign_nodename_prefix;
    std::map<std::string, std::string> attrs;
    // A member presenting this token is the broker identity member (spec 4.1): it is registered
    // with the broker's NodeID
    std::string broker_identity_token;
    // false: an older broker without sessions, ConnectionsClosed and ConnectionsResumed
    bool send_session = true;
    // Not accepted in the handshake if requested
    std::string refuse_scheme;
    // Called for each handshake before it is answered
    std::function<void()> on_handshake;
};

class TestBroker;

class TestBrokerMember : public RobotRaconteur::detail::ManagedTransportStreamBase
{
  public:
    TestBrokerMember(const std::shared_ptr<TestBroker>& broker, const RR_SHARED_PTR<RobotRaconteurNode>& node)
        : ManagedTransportStreamBase(node), broker(broker)
    {}

    void StartMember(const RR_SHARED_PTR<mt_socket>& s)
    {
        {
            boost::mutex::scoped_lock lock(socket_lock);
            socket = RR_MAKE_SHARED<mt_managed_socket>(GetNode(), s);
        }
        AsyncAttachStream(true, NodeID::GetAny(), "", [](const RR_SHARED_PTR<RobotRaconteurException>&) {});
    }

    // Identity reported in the handshake
    std::mutex info_lock;
    bool joined = false;
    NodeID nodeid;
    std::string nodename;
    std::vector<std::string> schemes;
    bool role_client = false;
    bool role_server = false;
    bool can_listen = false;
    std::string service_nonce;

    typedef std::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&)>
        request_handler;

    void AsyncRequest(const RR_INTRUSIVE_PTR<MessageEntry>& req, request_handler h)
    {
        uint32_t id;
        {
            std::lock_guard<std::mutex> lock(trans_lock);
            id = ++next_id;
            pending[id] = h;
        }
        req->EntryType = MessageEntryType_FunctionCallReq;
        req->ServicePath = mtu::CONTROL_SERVICE_PATH;
        req->RequestID = id;
        Send(req);
    }

    // Blocking request for test code
    RR_INTRUSIVE_PTR<MessageEntry> Request(const RR_INTRUSIVE_PTR<MessageEntry>& req)
    {
        std::mutex m;
        std::condition_variable cv;
        bool done = false;
        RR_INTRUSIVE_PTR<MessageEntry> ret;
        RR_SHARED_PTR<RobotRaconteurException> err;
        AsyncRequest(req,
                     [&](const RR_INTRUSIVE_PTR<MessageEntry>& r, const RR_SHARED_PTR<RobotRaconteurException>& e) {
                         std::lock_guard<std::mutex> l(m);
                         ret = r;
                         err = e;
                         done = true;
                         cv.notify_all();
                     });
        std::unique_lock<std::mutex> l(m);
        if (!cv.wait_for(l, std::chrono::seconds(10), [&] { return done; }))
            throw RequestTimeoutException("Test broker request timed out");
        if (err)
            RobotRaconteurExceptionUtil::DownCastAndThrowException(err);
        return ret;
    }

    void Send(const RR_INTRUSIVE_PTR<MessageEntry>& e)
    {
        RR_INTRUSIVE_PTR<Message> m = CreateMessage();
        m->header = CreateMessageHeader();
        m->header->SenderNodeID = GetNode()->NodeID();
        {
            std::lock_guard<std::mutex> l(info_lock);
            m->header->ReceiverNodeID = nodeid;
        }
        m->entries.push_back(e);
        AsyncSendMessage(m, [](const RR_SHARED_PTR<RobotRaconteurException>&) {});
    }

    RR_OVIRTUAL void MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE;

    RR_OVIRTUAL void Close() RR_OVERRIDE;

    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL uint32_t GetRemoteEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL void CheckConnection(uint32_t) RR_OVERRIDE {}
    RR_OVIRTUAL RR_SHARED_PTR<Transport> GetTransport() RR_OVERRIDE { return RR_SHARED_PTR<Transport>(); }

    int NativeHandle()
    {
        boost::mutex::scoped_lock l(socket_lock);
        return socket->NativeHandle();
    }

    std::string ProtocolURL(const std::string& scheme)
    {
        std::lock_guard<std::mutex> l(info_lock);
        return scheme + ":///?nodeid=" + nodeid.ToString("D");
    }

  protected:
    RR_OVIRTUAL RR_INTRUSIVE_PTR<MessageEntry> ProcessStreamOpRequest(
        const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header) RR_OVERRIDE;

    std::weak_ptr<TestBroker> broker;
    std::mutex trans_lock;
    uint32_t next_id = 0;
    std::map<uint32_t, request_handler> pending;
    std::atomic<bool> closed{false};
};

// Pipes bytes in one direction
// Pipes bytes one way. Both pumps of a proxy pair share one strand, because each pump
// closes both sockets on error while the other pump may have operations in flight.
class TestBrokerPump : public std::enable_shared_from_this<TestBrokerPump>
{
  public:
    typedef boost::asio::strand<boost::asio::io_context::executor_type> strand_type;
    RR_SHARED_PTR<mt_socket> from;
    RR_SHARED_PTR<mt_socket> to;
    std::shared_ptr<strand_type> strand;
    std::atomic<uint64_t>* counter;
    std::vector<uint8_t> buf;

    TestBrokerPump(RR_SHARED_PTR<mt_socket> f, RR_SHARED_PTR<mt_socket> t, std::shared_ptr<strand_type> st,
                   std::atomic<uint64_t>* c)
        : from(f), to(t), strand(st), counter(c), buf(65536)
    {}

    void Start()
    {
        auto self = shared_from_this();
        boost::asio::dispatch(*strand, [self]() { self->DoRead(); });
    }

  private:
    void DoRead()
    {
        auto self = shared_from_this();
        from->async_read_some(
            boost::asio::buffer(buf),
            boost::asio::bind_executor(*strand, [self](const boost::system::error_code& ec, size_t n) {
                if (ec)
                {
                    self->Stop();
                    return;
                }
                *self->counter += n;
                boost::asio::async_write(
                    *self->to, boost::asio::buffer(self->buf.data(), n),
                    boost::asio::bind_executor(*self->strand, [self](const boost::system::error_code& ec2, size_t) {
                        if (ec2)
                        {
                            self->Stop();
                            return;
                        }
                        self->DoRead();
                    }));
            }));
    }

    void Stop()
    {
        boost::system::error_code ec;
        from->close(ec);
        to->close(ec);
    }
};

struct TestBrokerProxy
{
    RR_SHARED_PTR<mt_socket> a;
    RR_SHARED_PTR<mt_socket> b;
};

class TestBroker : public std::enable_shared_from_this<TestBroker>
{
  public:
    TestBroker(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& dir, const TestBrokerPolicy& policy)
        : node(node), dir(dir), policy(policy)
    {
        control_path = dir + "/broker.sock";
        data_path = dir + "/data.sock";
        listen_dir = dir + "/l";
        mkdir(listen_dir.c_str(), 0700);
    }

    RR_SHARED_PTR<RobotRaconteurNode> node;
    std::string dir;
    TestBrokerPolicy policy;
    std::string control_path;
    std::string data_path;
    std::string listen_dir;

    std::atomic<uint64_t> data_bytes{0};
    std::atomic<int> services_changed_count{0};
    std::atomic<int> rejected_count{0};
    std::atomic<int> assigned_count{0};
    std::atomic<int> resumed_count{0};

    std::mutex lock;
    std::vector<RR_SHARED_PTR<TestBrokerMember> > members;
    // ticket -> (proxy, is requester side)
    std::map<std::string, std::pair<std::shared_ptr<TestBrokerProxy>, bool> > proxy_tickets;
    struct ConnRecord
    {
        RR_WEAK_PTR<TestBrokerMember> a;
        RR_WEAK_PTR<TestBrokerMember> b;
        bool direct = false;
        NodeID a_id;
        NodeID b_id;
        bool a_closed = false;
        bool b_closed = false;
    };
    // Scopes connection ids, new for each broker
    std::string session = mtu::NewTicket(node.get());
    size_t ConnectionCount()
    {
        std::lock_guard<std::mutex> l(lock);
        return connections.size();
    }
    std::map<uint64_t, ConnRecord> connections;
    // Starts above 32 bits so that every test uses ids that need the full uint64 (spec §2.6)
    static const uint64_t first_conn_id = 0x100000000ull;
    uint64_t next_conn_id = first_conn_id - 1;
    bool closed = false;

    RR_SHARED_PTR<mt_acceptor> control_acceptor;
    RR_SHARED_PTR<mt_acceptor> data_acceptor;

    void Start()
    {
        unlink(control_path.c_str());
        unlink(data_path.c_str());
        auto& io = node->GetThreadPool()->get_io_context();
        control_acceptor.reset(new mt_acceptor(io, boost::asio::local::stream_protocol::endpoint(control_path)));
        chmod(control_path.c_str(), 0600);
        data_acceptor.reset(new mt_acceptor(io, boost::asio::local::stream_protocol::endpoint(data_path)));
        chmod(data_path.c_str(), 0600);
        AcceptControl();
        AcceptData();
    }

    // Simulates a broker crash: closes all sockets
    void Close()
    {
        std::vector<RR_SHARED_PTR<TestBrokerMember> > m;
        {
            std::lock_guard<std::mutex> l(lock);
            closed = true;
            m.swap(members);
            proxy_tickets.clear();
        }
        boost::system::error_code ec;
        if (control_acceptor)
            control_acceptor->close(ec);
        if (data_acceptor)
            data_acceptor->close(ec);
        for (auto& e : m)
            e->Close();
        unlink(control_path.c_str());
        unlink(data_path.c_str());
    }

    RR_SHARED_PTR<TestBrokerMember> FindMember(const std::string& nodename)
    {
        std::lock_guard<std::mutex> l(lock);
        for (auto& m : members)
        {
            std::lock_guard<std::mutex> l2(m->info_lock);
            if (m->joined && m->nodename == nodename)
                return m;
        }
        return RR_SHARED_PTR<TestBrokerMember>();
    }

    RR_SHARED_PTR<TestBrokerMember> FindMemberByID(const NodeID& id)
    {
        std::lock_guard<std::mutex> l(lock);
        for (auto& m : members)
        {
            std::lock_guard<std::mutex> l2(m->info_lock);
            if (m->joined && m->nodeid == id)
                return m;
        }
        return RR_SHARED_PTR<TestBrokerMember>();
    }

    size_t MemberCount()
    {
        std::lock_guard<std::mutex> l(lock);
        size_t n = 0;
        for (auto& m : members)
        {
            std::lock_guard<std::mutex> l2(m->info_lock);
            if (m->joined)
                n++;
        }
        return n;
    }

    void RemoveMember(TestBrokerMember* m)
    {
        std::lock_guard<std::mutex> l(lock);
        members.erase(std::remove_if(members.begin(), members.end(),
                                     [m](const RR_SHARED_PTR<TestBrokerMember>& e) { return e.get() == m; }),
                      members.end());
    }

    // Revoke a broker-arranged connection on both ends
    void Revoke(uint64_t conn_id)
    {
        ConnRecord r;
        {
            std::lock_guard<std::mutex> l(lock);
            auto e = connections.find(conn_id);
            if (e == connections.end())
                return;
            r = e->second;
            connections.erase(e);
        }
        std::vector<RR_SHARED_PTR<TestBrokerMember> > ms;
        ms.push_back(r.a.lock());
        ms.push_back(r.b.lock());
        for (auto& m : ms)
        {
            if (!m)
                continue;
            RR_INTRUSIVE_PTR<MessageEntry> req =
                CreateMessageEntry(MessageEntryType_FunctionCallReq, "CloseConnections");
            mtu::AddUInt64Array(req, "connection_ids", std::vector<uint64_t>{conn_id});
            try
            {
                m->Request(req);
            }
            catch (ConnectionException&)
            {
                // The member's link is down. It learns of the revocation when it resumes.
            }
        }
    }

    // Ask a member to open a direct listener with the given ticket. Returns the address.
    std::string SendIncomingDirect(const RR_SHARED_PTR<TestBrokerMember>& m, const std::string& ticket,
                                   uint64_t connection_id = 9999, const std::string& peer_nodeid = "")
    {
        RR_INTRUSIVE_PTR<MessageEntry> req =
            CreateMessageEntry(MessageEntryType_FunctionCallReq, "IncomingTransportConnection");
        mtu::AddString(req, "mode", "direct");
        mtu::AddString(req, "ticket", ticket);
        mtu::AddUInt64(req, "connection_id", connection_id);
        mtu::AddString(req, "listen_dir", listen_dir);
        if (!peer_nodeid.empty())
        {
            mtu::AddString(req, "peer_nodeid", peer_nodeid);
            mtu::AddUInt32(req, "verified", 1);
        }
        RR_INTRUSIVE_PTR<MessageEntry> ret = m->Request(req);
        return mtu::GetString(ret, "address");
    }

    // Called by members
    RR_INTRUSIVE_PTR<MessageEntry> Handshake(const RR_SHARED_PTR<TestBrokerMember>& m,
                                             const RR_INTRUSIVE_PTR<MessageEntry>& req,
                                             const RR_INTRUSIVE_PTR<MessageHeader>& header);

    void HandleRequest(const RR_SHARED_PTR<TestBrokerMember>& m, const RR_INTRUSIVE_PTR<MessageEntry>& req);

  protected:
    void AcceptControl()
    {
        auto self = shared_from_this();
        RR_SHARED_PTR<mt_socket> s(new mt_socket(node->GetThreadPool()->get_io_context()));
        control_acceptor->async_accept(*s, [self, s](const boost::system::error_code& ec) {
            if (ec)
                return;
            auto m = RR_MAKE_SHARED<TestBrokerMember>(self, self->node);
            {
                std::lock_guard<std::mutex> l(self->lock);
                if (self->closed)
                    return;
                self->members.push_back(m);
            }
            m->StartMember(s);
            self->AcceptControl();
        });
    }

    void AcceptData()
    {
        auto self = shared_from_this();
        RR_SHARED_PTR<mt_socket> s(new mt_socket(node->GetThreadPool()->get_io_context()));
        data_acceptor->async_accept(*s, [self, s](const boost::system::error_code& ec) {
            if (ec)
                return;
            self->AcceptData();
            // The preface runs on a ManagedSocket; the pumps use the raw socket after it finishes
            auto ms = RR_MAKE_SHARED<mt_managed_socket>(self->node, s);
            mtu::AsyncServerReadPreface(
                self->node, ms, 5000,
                [self, s, ms](const std::vector<uint8_t>& ticket, uint16_t status,
                              const RR_SHARED_PTR<RobotRaconteurException>& err) {
                    if (err)
                        return;
                    std::shared_ptr<TestBrokerProxy> p;
                    bool side_a = false;
                    if (status == mtu::PrefaceStatus_OK)
                    {
                        std::lock_guard<std::mutex> l(self->lock);
                        auto e = self->proxy_tickets.find(mtu::EncodeTicket(ticket));
                        if (e != self->proxy_tickets.end())
                        {
                            // Tickets are single use
                            p = e->second.first;
                            side_a = e->second.second;
                            self->proxy_tickets.erase(e);
                        }
                        else
                        {
                            status = mtu::PrefaceStatus_BadTicket;
                        }
                    }
                    mtu::AsyncServerWritePrefaceReply(
                        self->node, ms, status,
                        [self, s, ms, p, side_a](const RR_SHARED_PTR<RobotRaconteurException>& err2) {
                            if (err2 || !p)
                            {
                                ms->Close();
                                return;
                            }
                            RR_SHARED_PTR<mt_socket> a, b;
                            {
                                std::lock_guard<std::mutex> l(self->lock);
                                if (side_a)
                                    p->a = s;
                                else
                                    p->b = s;
                                a = p->a;
                                b = p->b;
                            }
                            if (a && b)
                            {
                                auto st = std::make_shared<TestBrokerPump::strand_type>(
                                    boost::asio::make_strand(self->node->GetThreadPool()->get_io_context()));
                                std::make_shared<TestBrokerPump>(a, b, st, &self->data_bytes)->Start();
                                std::make_shared<TestBrokerPump>(b, a, st, &self->data_bytes)->Start();
                            }
                        });
                });
        });
    }
};

inline RR_INTRUSIVE_PTR<MessageEntry> TestBrokerMember::ProcessStreamOpRequest(
    const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header)
{
    if (request->MemberName == "ManagedConnect")
    {
        auto b = broker.lock();
        if (!b)
            return RR_INTRUSIVE_PTR<MessageEntry>();
        return b->Handshake(RR_STATIC_POINTER_CAST<TestBrokerMember>(shared_from_this()), request, header);
    }
    return ASIOStreamBaseTransport::ProcessStreamOpRequest(request, header);
}

inline void TestBrokerMember::MessageReceived(const RR_INTRUSIVE_PTR<Message>& m)
{
    if (m->entries.size() != 1)
        return;
    RR_INTRUSIVE_PTR<MessageEntry> e = m->entries[0];
    if (e->ServicePath != mtu::CONTROL_SERVICE_PATH)
        return;
    if (e->EntryType == MessageEntryType_FunctionCallRes)
    {
        request_handler h;
        {
            std::lock_guard<std::mutex> l(trans_lock);
            auto t = pending.find(e->RequestID);
            if (t == pending.end())
                return;
            h = t->second;
            pending.erase(t);
        }
        if (e->Error != MessageErrorType_None)
            h(RR_INTRUSIVE_PTR<MessageEntry>(), RobotRaconteurExceptionUtil::MessageEntryToException(e));
        else
            h(e, RR_SHARED_PTR<RobotRaconteurException>());
        return;
    }
    if (e->EntryType == MessageEntryType_FunctionCallReq)
    {
        auto b = broker.lock();
        if (!b)
            return;
        b->HandleRequest(RR_STATIC_POINTER_CAST<TestBrokerMember>(shared_from_this()), e);
    }
}

inline void TestBrokerMember::Close()
{
    if (closed.exchange(true))
        return;
    CloseSocket();
    try
    {
        ASIOStreamBaseTransport::Close();
    }
    catch (std::exception&)
    {}
    std::map<uint32_t, request_handler> p;
    {
        std::lock_guard<std::mutex> l(trans_lock);
        p.swap(pending);
    }
    for (auto& e : p)
        e.second(RR_INTRUSIVE_PTR<MessageEntry>(), RR_MAKE_SHARED<ConnectionException>("Member closed"));
    auto b = broker.lock();
    if (b)
        b->RemoveMember(this);
}

static inline RR_INTRUSIVE_PTR<MessageEntry> TestBroker_response(const RR_INTRUSIVE_PTR<MessageEntry>& req)
{
    RR_INTRUSIVE_PTR<MessageEntry> ret = CreateMessageEntry(MessageEntryType_FunctionCallRes, req->MemberName);
    ret->ServicePath = mtu::CONTROL_SERVICE_PATH;
    ret->RequestID = req->RequestID;
    return ret;
}

inline RR_INTRUSIVE_PTR<MessageEntry> TestBroker::Handshake(const RR_SHARED_PTR<TestBrokerMember>& m,
                                                            const RR_INTRUSIVE_PTR<MessageEntry>& req,
                                                            const RR_INTRUSIVE_PTR<MessageHeader>& header)
{
    RR_INTRUSIVE_PTR<MessageEntry> ret = CreateMessageEntry(MessageEntryType_StreamOpRet, req->MemberName);

    std::vector<uint32_t> caps = mtu::GetUInt32Array(req, "capabilities");
    uint32_t version = mtu::SelectHighestVersion(mtu::GetCapabilityPage(caps, mtu::CAPABILITY_CONTROL_PAGE) &
                                                 mtu::SUPPORTED_CONTROL_VERSIONS);
    uint32_t member_caps = mtu::GetCapabilityPage(caps, mtu::CAPABILITY_MEMBER_PAGE) & mtu::KNOWN_MEMBER_CAPABILITIES;
    if (version == 0)
    {
        rejected_count++;
        mtu::SetEntryError(ret, MessageErrorType_ProtocolError, "RobotRaconteur.ProtocolError", "Unsupported version");
        return ret;
    }

    std::string token = mtu::GetString(req, "token");
    bool designated = !policy.broker_identity_token.empty() && token == policy.broker_identity_token;
    if (!policy.token.empty() && !designated && token != policy.token)
    {
        rejected_count++;
        mtu::SetEntryError(ret, MessageErrorType_AuthenticationError, "RobotRaconteur.AuthenticationError",
                           "Invalid broker token");
        return ret;
    }

    if (policy.require_same_uid)
    {
        int fd = m->NativeHandle();
#ifdef __linux__
        ucred cred = {};
        socklen_t len = sizeof(cred);
        bool same_uid = getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) == 0 && cred.uid == getuid();
#else
        uid_t peer_uid = 0;
        gid_t peer_gid = 0;
        bool same_uid = getpeereid(fd, &peer_uid, &peer_gid) == 0 && peer_uid == getuid();
#endif
        if (!same_uid)
        {
            rejected_count++;
            mtu::SetEntryError(ret, MessageErrorType_AuthenticationError, "RobotRaconteur.AuthenticationError",
                               "Member user not permitted");
            return ret;
        }
    }

    if (policy.on_handshake)
        policy.on_handshake();

    std::vector<std::string> schemes = mtu::GetStringList(node.get(), req, "schemes");
    schemes.erase(std::remove(schemes.begin(), schemes.end(), policy.refuse_scheme), schemes.end());
    std::string role = mtu::GetString(req, "role");
    std::string nodeid_s = mtu::GetString(req, "nodeid");
    std::string nodename = mtu::GetString(req, "nodename");

    // A member keeps its own NodeID; the broker identity member must use the broker's
    NodeID header_id = header ? header->SenderNodeID : NodeID::GetAny();
    NodeID broker_id = node->NodeID();
    NodeID id;
    if (designated)
    {
        if ((!header_id.IsAnyNode() && header_id != broker_id) || (!nodeid_s.empty() && NodeID(nodeid_s) != broker_id))
        {
            rejected_count++;
            mtu::SetEntryError(ret, MessageErrorType_PermissionDenied, "RobotRaconteur.PermissionDenied",
                               "The broker identity member must use the broker NodeID");
            return ret;
        }
        id = broker_id;
    }
    else if (!header_id.IsAnyNode())
    {
        id = header_id;
    }
    else
    {
        id = nodeid_s.empty() ? NodeID::NewUniqueID() : NodeID(nodeid_s);
    }
    bool in_use = !designated && id == broker_id;
    {
        std::lock_guard<std::mutex> l(lock);
        for (auto& e : members)
        {
            if (e.get() == m.get())
                continue;
            std::lock_guard<std::mutex> l2(e->info_lock);
            if (e->joined && e->nodeid == id)
                in_use = true;
        }
    }
    if (in_use)
    {
        rejected_count++;
        mtu::SetEntryError(ret, MessageErrorType_InvalidOperation, "RobotRaconteur.NodeIDAlreadyInUse",
                           "NodeID " + id.ToString() + " already in use");
        return ret;
    }
    if (nodename.empty() && !policy.assign_nodename_prefix.empty())
    {
        nodename = policy.assign_nodename_prefix + boost::lexical_cast<std::string>(++assigned_count);
    }

    {
        std::lock_guard<std::mutex> l(m->info_lock);
        m->nodeid = id;
        m->nodename = nodename;
        m->schemes = schemes;
        m->role_client = role.find("client") != std::string::npos;
        m->role_server = role.find("server") != std::string::npos;
        m->can_listen = (member_caps & mtu::CAPABILITY_MEMBER_CAN_LISTEN) != 0;
        m->joined = true;
    }

    std::vector<uint32_t> ret_caps;
    ret_caps.push_back(mtu::CAPABILITY_CONTROL_PAGE | version);
    ret_caps.push_back(mtu::CAPABILITY_MEMBER_PAGE | member_caps);
    mtu::AddUInt32Array(ret, "capabilities", ret_caps);
    mtu::AddStringList(node.get(), ret, "schemes", schemes);
    mtu::AddString(ret, "nodeid", id.ToString());
    if (!nodename.empty())
        mtu::AddString(ret, "nodename", nodename);
    mtu::AddString(ret, "data_address", data_path);
    mtu::AddString(ret, "listen_dir", listen_dir);
    std::vector<std::string> flags;
    if (policy.exclusive)
        flags.push_back("exclusive");
    if (policy.close_direct_on_broker_loss)
        flags.push_back("close_direct_on_broker_loss");
    mtu::AddStringList(node.get(), ret, "flags", flags);
    if (policy.send_session)
        mtu::AddString(ret, "session", session);
    return ret;
}

inline void TestBroker::HandleRequest(const RR_SHARED_PTR<TestBrokerMember>& m,
                                      const RR_INTRUSIVE_PTR<MessageEntry>& req)
{
    RR_INTRUSIVE_PTR<MessageEntry> ret = TestBroker_response(req);
    try
    {
        if (req->MemberName == "ServicesChanged")
        {
            {
                std::lock_guard<std::mutex> l(m->info_lock);
                m->service_nonce = mtu::GetString(req, "service_nonce");
            }
            services_changed_count++;
            m->Send(ret);
            return;
        }

        if (policy.send_session && (req->MemberName == "ConnectionsClosed" || req->MemberName == "ConnectionsResumed"))
        {
            bool resumed = req->MemberName == "ConnectionsResumed";
            NodeID id;
            {
                std::lock_guard<std::mutex> l(m->info_lock);
                id = m->nodeid;
            }
            std::vector<uint64_t> close_ids;
            for (uint64_t c : mtu::GetUInt64Array(req, "connection_ids"))
            {
                std::lock_guard<std::mutex> l(lock);
                auto e = connections.find(c);
                bool is_a = e != connections.end() && e->second.direct && e->second.a_id == id;
                bool is_b = e != connections.end() && e->second.direct && e->second.b_id == id;
                if (!is_a && !is_b)
                {
                    close_ids.push_back(c);
                    continue;
                }
                if (resumed)
                {
                    (is_a ? e->second.a : e->second.b) = m;
                    continue;
                }
                (is_a ? e->second.a_closed : e->second.b_closed) = true;
                if (e->second.a_closed && e->second.b_closed)
                    connections.erase(e);
            }
            if (resumed)
            {
                resumed_count++;
                mtu::AddUInt64Array(ret, "close_ids", close_ids);
            }
            m->Send(ret);
            return;
        }

        if (req->MemberName == "QueryNodes")
        {
            std::vector<std::string> schemes = mtu::GetStringList(node.get(), req, "schemes");
            std::vector<std::string> ids, names, urls, nonces;
            std::vector<RR_SHARED_PTR<TestBrokerMember> > ms;
            {
                std::lock_guard<std::mutex> l(lock);
                ms = members;
            }
            for (auto& e : ms)
            {
                std::lock_guard<std::mutex> l(e->info_lock);
                if (!e->joined || !e->role_server || e.get() == m.get())
                    continue;
                for (auto& s : schemes)
                {
                    if (std::find(e->schemes.begin(), e->schemes.end(), s) == e->schemes.end())
                        continue;
                    ids.push_back(e->nodeid.ToString());
                    names.push_back(e->nodename);
                    urls.push_back(s + ":///?nodeid=" + e->nodeid.ToString("D"));
                    nonces.push_back(e->service_nonce);
                }
            }
            mtu::AddStringList(node.get(), ret, "nodeids", ids);
            mtu::AddStringList(node.get(), ret, "nodenames", names);
            mtu::AddStringList(node.get(), ret, "urls", urls);
            mtu::AddStringList(node.get(), ret, "service_nonces", nonces);
            m->Send(ret);
            return;
        }

        if (req->MemberName == "RequestTransportConnection")
        {
            std::string url = mtu::GetString(req, "url");
            std::string prefer = mtu::GetString(req, "prefer");
            ParseConnectionURLResult u = ParseConnectionURL(url);

            RR_SHARED_PTR<TestBrokerMember> target;
            bool ambiguous = false;
            {
                std::lock_guard<std::mutex> l(lock);
                for (auto& e : members)
                {
                    std::lock_guard<std::mutex> l2(e->info_lock);
                    if (!e->joined || !e->role_server || e.get() == m.get())
                        continue;
                    if (std::find(e->schemes.begin(), e->schemes.end(), u.scheme) == e->schemes.end())
                        continue;
                    if (!u.nodeid.IsAnyNode() && e->nodeid != u.nodeid)
                        continue;
                    if (!u.nodename.empty() && e->nodename != u.nodename)
                        continue;
                    if (target)
                        ambiguous = true;
                    target = e;
                }
            }
            if (ambiguous)
            {
                mtu::SetEntryError(ret, MessageErrorType_InvalidArgument, "RobotRaconteur.InvalidArgument",
                                   "URL matches more than one member");
                m->Send(ret);
                return;
            }
            if (!target)
            {
                mtu::SetEntryError(ret, MessageErrorType_NodeNotFound, "RobotRaconteur.NodeNotFound", "Node not found");
                m->Send(ret);
                return;
            }

            std::string mode = "direct";
            {
                std::lock_guard<std::mutex> l(target->info_lock);
                if (!target->can_listen)
                    mode = "relay";
            }
            if (prefer == "relay" || policy.force_mode == "relay")
                mode = "relay";
            if (policy.force_mode == "direct" && prefer != "relay")
                mode = "direct";

            uint64_t conn_id;
            {
                std::lock_guard<std::mutex> l(lock);
                conn_id = ++next_conn_id;
                ConnRecord r;
                r.a = m;
                r.b = target;
                r.direct = mode == "direct";
                connections[conn_id] = r;
            }

            NodeID a_id, b_id;
            std::string a_name, b_name;
            {
                std::lock_guard<std::mutex> l(m->info_lock);
                a_id = m->nodeid;
                a_name = m->nodename;
            }
            {
                std::lock_guard<std::mutex> l(target->info_lock);
                b_id = target->nodeid;
                b_name = target->nodename;
            }
            {
                std::lock_guard<std::mutex> l(lock);
                connections[conn_id].a_id = a_id;
                connections[conn_id].b_id = b_id;
            }

            RR_INTRUSIVE_PTR<MessageEntry> inc =
                CreateMessageEntry(MessageEntryType_FunctionCallReq, "IncomingTransportConnection");
            mtu::AddString(inc, "mode", mode);
            mtu::AddUInt64(inc, "connection_id", conn_id);
            mtu::AddString(inc, "url", url);
            mtu::AddString(inc, "peer_nodeid", a_id.ToString());
            mtu::AddString(inc, "peer_nodename", a_name);
            mtu::AddString(inc, "peer_username", "testuser");
            mtu::AddUInt32(inc, "verified", policy.attest_verified ? 1 : 0);
            mtu::AddStringMap(node.get(), inc, "attrs", policy.attrs);

            mtu::AddString(ret, "mode", mode);
            mtu::AddUInt64(ret, "connection_id", conn_id);
            mtu::AddString(ret, "peer_nodeid", b_id.ToString());
            mtu::AddString(ret, "peer_nodename", b_name);
            mtu::AddUInt32(ret, "verified", policy.attest_verified ? 1 : 0);
            mtu::AddStringMap(node.get(), ret, "attrs", policy.attrs);

            if (mode == "relay")
            {
                std::string ta = mtu::NewTicket(node.get());
                std::string tb = mtu::NewTicket(node.get());
                auto p = std::make_shared<TestBrokerProxy>();
                {
                    std::lock_guard<std::mutex> l(lock);
                    proxy_tickets[ta] = std::make_pair(p, true);
                    proxy_tickets[tb] = std::make_pair(p, false);
                }
                mtu::AddString(inc, "ticket", tb);
                mtu::AddString(inc, "address", data_path);
                mtu::AddString(ret, "ticket", ta);
                mtu::AddString(ret, "address", data_path);
                target->AsyncRequest(
                    inc, [](const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&) {});
                m->Send(ret);
                return;
            }

            std::string ticket = mtu::NewTicket(node.get());
            mtu::AddString(inc, "ticket", ticket);
            mtu::AddString(ret, "ticket", ticket);
            mtu::AddString(inc, "listen_dir", listen_dir);

            if (policy.bogus_direct_address || !policy.direct_address_override.empty())
            {
                mtu::AddString(ret, "address",
                               policy.bogus_direct_address ? listen_dir + "/nobody-listens.sock"
                                                           : policy.direct_address_override);
                m->Send(ret);
                return;
            }

            target->AsyncRequest(inc, [m, ret](const RR_INTRUSIVE_PTR<MessageEntry>& r,
                                               const RR_SHARED_PTR<RobotRaconteurException>& err) {
                if (err)
                {
                    mtu::SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                                       err->what());
                }
                else
                {
                    mtu::AddString(ret, "address", mtu::GetString(r, "address"));
                }
                m->Send(ret);
            });
            return;
        }

        mtu::SetEntryError(ret, MessageErrorType_MemberNotFound, "RobotRaconteur.MemberNotFound", "Unknown op");
        m->Send(ret);
    }
    catch (std::exception& exp)
    {
        RR_INTRUSIVE_PTR<MessageEntry> ret2 = TestBroker_response(req);
        RobotRaconteurExceptionUtil::ExceptionToMessageEntry(exp, ret2);
        m->Send(ret2);
    }
}

} // namespace test
} // namespace RobotRaconteur
