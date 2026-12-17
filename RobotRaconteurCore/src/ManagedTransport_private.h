// Copyright 2011-2026 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#define BOOST_ASIO_HAS_LOCAL_SOCKETS 1

#include "RobotRaconteur/ManagedTransport.h"
#include "RobotRaconteur/ASIOStreamBaseTransport.h"
#include <boost/asio.hpp>
#include <boost/array.hpp>
#include <list>
#include <set>

namespace RobotRaconteur
{
namespace detail
{

typedef boost::asio::local::stream_protocol::socket ManagedTransport_socket;
typedef boost::asio::local::stream_protocol::acceptor ManagedTransport_acceptor;

// An AF_UNIX socket and the mutex that guards every call on it. asio sockets are not safe for
// concurrent calls, so nothing touches the socket except through this class. Async operations
// start through the RobotRaconteurNode asio wrappers so they cannot race node shutdown. AsyncRead
// and AsyncWrite transfer a whole buffer one locked step at a time, unlike boost::asio::async_read
// and async_write, whose continuations call the socket without the lock.
class ManagedSocket : public RR_ENABLE_SHARED_FROM_THIS<ManagedSocket>, private boost::noncopyable
{
  public:
    typedef boost::function<void(const boost::system::error_code&, size_t)> io_handler;
    typedef boost::function<void(const boost::system::error_code&)> connect_handler;

    explicit ManagedSocket(const RR_SHARED_PTR<RobotRaconteurNode>& node);
    // Take over a socket no other code uses
    ManagedSocket(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<ManagedTransport_socket>& socket);

    // Take ownership of a connected descriptor (not on Windows). After Close() the descriptor is
    // closed and ConnectionException thrown.
    void Assign(int fd);

    // The Async functions return false if the node has been released, and then never call the
    // handler. After node shutdown they either post operation_aborted or start an operation that
    // Close() aborts. After Close() they post operation_aborted, so a socket closed before its
    // connect or Assign() never opens.
    bool AsyncConnect(const std::string& path, const connect_handler& handler);
    bool AsyncReadSome(mutable_buffers& b, const io_handler& handler);
    bool AsyncWriteSome(const_buffers& b, const io_handler& handler);
    // Transfer exactly len bytes. The buffer must stay valid until the handler runs.
    bool AsyncRead(void* data, size_t len, const io_handler& handler);
    bool AsyncWrite(const void* data, size_t len, const io_handler& handler);

    // Returns true if the socket was open. Later operations fail.
    bool Close();
    bool IsOpen();
    int NativeHandle();

  private:
    friend class ManagedAcceptor;

    // Call with lock held
    bool PostAborted(const io_handler& handler);
    bool ReadMore(uint8_t* data, size_t len, size_t done, const io_handler& handler);
    bool WriteMore(const uint8_t* data, size_t len, size_t done, const io_handler& handler);
    void ReadDone(uint8_t* data, size_t len, size_t done, const io_handler& handler,
                  const boost::system::error_code& ec, size_t n);
    void WriteDone(const uint8_t* data, size_t len, size_t done, const io_handler& handler,
                   const boost::system::error_code& ec, size_t n);

    RR_WEAK_PTR<RobotRaconteurNode> node;
    boost::mutex lock;
    RR_SHARED_PTR<ManagedTransport_socket> socket;
    bool closed;
};

// An AF_UNIX listener and the mutex that guards every call on it
class ManagedAcceptor : private boost::noncopyable
{
  public:
    explicit ManagedAcceptor(const RR_SHARED_PTR<RobotRaconteurNode>& node);

    // Bind to path (owner-only permissions) and listen
    void Listen(const std::string& path, int backlog);
    // asio writes to peer when the accept completes, so the caller must not use or close peer
    // until the handler runs. Close() the acceptor instead to abort.
    bool AsyncAccept(const RR_SHARED_PTR<ManagedSocket>& peer, const ManagedSocket::connect_handler& handler);
    void Close();

  private:
    RR_WEAK_PTR<RobotRaconteurNode> node;
    boost::mutex lock;
    RR_SHARED_PTR<ManagedTransport_acceptor> acceptor;
};

namespace ManagedTransportUtil
{
// Handshake capability codes: page (TransportCapabilityCode_PAGE_MASK) | bits, as for CreateConnection
// Control page: one bit per control protocol version
static const uint32_t CAPABILITY_CONTROL_PAGE = 0x10000000;
static const uint32_t CAPABILITY_CONTROL_V1 = 0x00000001;
// Control protocol versions this implementation supports
static const uint32_t SUPPORTED_CONTROL_VERSIONS = CAPABILITY_CONTROL_V1;
// Member page: member features
static const uint32_t CAPABILITY_MEMBER_PAGE = 0x10100000;
static const uint32_t CAPABILITY_MEMBER_CAN_LISTEN = 0x00000001;
static const uint32_t CAPABILITY_MEMBER_FDPASS = 0x00000002;
// Member features this implementation recognizes
static const uint32_t KNOWN_MEMBER_CAPABILITIES = CAPABILITY_MEMBER_CAN_LISTEN | CAPABILITY_MEMBER_FDPASS;
// Data stream preface versions, as a bit mask
static const uint16_t PREFACE_V1 = 0x0001;
// Preface versions this implementation supports
static const uint16_t SUPPORTED_PREFACE_VERSIONS = PREFACE_V1;
// Preface magic, sent by both sides
static const boost::array<char, 4> PREFACE_MAGIC = {{'R', 'R', 'M', 'T'}};
// Size of the fixed preface header and of the preface reply
static const size_t PREFACE_HEADER_SIZE = 8;
// Pseudo service path for control requests
static const char CONTROL_SERVICE_PATH[] = "ManagedNodeControl"; // NOLINT(cppcoreguidelines-avoid-c-arrays)
// Maximum ticket length in bytes
static const size_t MAX_TICKET_LEN = 64;
// Minimum ticket length in bytes (128 bits)
static const size_t MIN_TICKET_LEN = 16;

enum PrefaceStatus
{
    PrefaceStatus_OK = 0,
    PrefaceStatus_BadTicket = 1,
    PrefaceStatus_UnsupportedVersion = 2,
    PrefaceStatus_Expired = 3,
    PrefaceStatus_Malformed = 4
};

// Ticket encoding: lowercase hex in control messages, raw bytes in the preface
bool DecodeTicket(boost::string_ref hex, std::vector<uint8_t>& out);
std::string EncodeTicket(const std::vector<uint8_t>& ticket);
// Hex ticket from the node's random number generator
std::string NewTicket(RobotRaconteurNode* node, size_t len = MIN_TICKET_LEN);
bool ConstantTimeEqual(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b);

// Capability helpers
// The bits of a page in a capability list (repeated pages are ORed), 0 if the page is absent
uint32_t GetCapabilityPage(const std::vector<uint32_t>& caps, uint32_t page);
// The highest bit set in a version mask, 0 if none
uint32_t SelectHighestVersion(uint32_t versions);
// True if exactly one bit is set
bool IsSingleBit(uint32_t v);

// Preface: "RRMT" | u16 supported versions mask | u16 ticket_len | ticket bytes (little endian)
std::vector<uint8_t> EncodePreface(const std::vector<uint8_t>& ticket);
// Preface reply: "RRMT" | u16 version | u16 status. The version is the selected version on OK
// (V1, the only one), otherwise the supported versions mask
std::vector<uint8_t> EncodePrefaceReply(uint16_t status);

// Dial side: write preface, read reply. Handler receives preface status or an exception.
void AsyncClientPreface(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<ManagedSocket>& socket,
                        const std::vector<uint8_t>& ticket, int32_t timeout_ms,
                        const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

// Accept side: read preface, return the received ticket. Does not write the reply.
void AsyncServerReadPreface(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<ManagedSocket>& socket,
                            int32_t timeout_ms,
                            const boost::function<void(const std::vector<uint8_t>&, uint16_t status,
                                                       const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

// Accept side: write reply status
void AsyncServerWritePrefaceReply(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                  const RR_SHARED_PTR<ManagedSocket>& socket, uint16_t status,
                                  const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

// Errors that mean the direct listener is not there yet
bool IsRetryableConnectError(const boost::system::error_code& ec);

// Message element helpers
void AddString(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, boost::string_ref value);
std::string GetString(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                      boost::string_ref default_value = "");
bool HasElement(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name);
void AddUInt32(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint32_t value);
uint32_t GetUInt32(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint32_t default_value = 0);
void AddUInt32Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                    const std::vector<uint32_t>& value);
std::vector<uint32_t> GetUInt32Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name);
void AddUInt64(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint64_t value);
uint64_t GetUInt64(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint64_t default_value = 0);
void AddUInt64Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                    const std::vector<uint64_t>& value);
std::vector<uint64_t> GetUInt64Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name);
void AddStringList(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                   const std::vector<std::string>& value);
std::vector<std::string> GetStringList(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e,
                                       boost::string_ref name);
void AddStringMap(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                  const std::map<std::string, std::string>& value);
std::map<std::string, std::string> GetStringMap(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e,
                                                boost::string_ref name);
void SetEntryError(const RR_INTRUSIVE_PTR<MessageEntry>& e, MessageErrorType err, boost::string_ref errorname,
                   boost::string_ref errorstring);

// Scheme validation
bool IsValidScheme(boost::string_ref scheme);
bool IsReservedScheme(boost::string_ref scheme);

std::string JoinSchemes(const std::vector<std::string>& schemes);

} // namespace ManagedTransportUtil

class ManagedTransportImpl;

// Base for stream transports that run over an AF_UNIX socket
class ManagedTransportStreamBase : public ASIOStreamBaseTransport
{
  public:
    ManagedTransportStreamBase(const RR_SHARED_PTR<RobotRaconteurNode>& node);

  protected:
    RR_OVIRTUAL void async_write_some(
        const_buffers& b,
        const boost::function<void(const boost::system::error_code& error, size_t bytes_transferred)>& handler)
        RR_OVERRIDE;

    RR_OVIRTUAL void async_read_some(
        mutable_buffers& b,
        const boost::function<void(const boost::system::error_code& error, size_t bytes_transferred)>& handler)
        RR_OVERRIDE;

    RR_OVIRTUAL size_t available() RR_OVERRIDE;

    void CloseSocket();

    // socket_lock guards the pointer; ManagedSocket guards the socket itself
    RR_SHARED_PTR<ManagedSocket> socket;
    boost::mutex socket_lock;
};

// Result of the ManagedConnect handshake
class ManagedConnectResult : public RRObject
{
  public:
    // Selected control protocol version bit
    uint32_t version;
    // Member page bits the broker recognised
    uint32_t member_capabilities;
    std::vector<std::string> schemes;
    std::string nodeid;
    std::string nodename;
    NodeID brokerid;
    std::string data_address;
    std::string listen_dir;
    std::set<std::string> flags;
    // Broker session id, which scopes connection ids. Empty if the broker sent none
    std::string session;

    ManagedConnectResult() : version(0), member_capabilities(0) {}

    RR_OVIRTUAL std::string RRType() RR_OVERRIDE { return "RobotRaconteur::detail::ManagedConnectResult"; }
};

class ManagedConnectArgs : public RRObject
{
  public:
    std::vector<std::string> schemes;
    std::string role;
    std::string token;
    std::string nodeid;
    std::string nodename;
    // Member page bits to offer
    uint32_t member_capabilities;
    ManagedConnectArgs() : member_capabilities(0) {}

    RR_OVIRTUAL std::string RRType() RR_OVERRIDE { return "RobotRaconteur::detail::ManagedConnectArgs"; }
};

// Control link (member side)
class ManagedTransportControl : public ManagedTransportStreamBase
{
  public:
    ManagedTransportControl(const RR_SHARED_PTR<ManagedTransportImpl>& impl,
                            const RR_SHARED_PTR<RobotRaconteurNode>& node);

    void AsyncStartControl(const RR_SHARED_PTR<ManagedSocket>& socket, const RR_SHARED_PTR<ManagedConnectArgs>& args,
                           const boost::function<void(const RR_SHARED_PTR<ManagedConnectResult>&,
                                                      const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

    // Send a control request. The handler receives the response entry, or an error
    void AsyncRequest(const RR_INTRUSIVE_PTR<MessageEntry>& request, int32_t timeout_ms,
                      const boost::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&,
                                                 const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

    void SendControlResponse(const RR_INTRUSIVE_PTR<MessageEntry>& response);

    RR_OVIRTUAL void MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE;

    RR_OVIRTUAL void Close() RR_OVERRIDE;
    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE;
    RR_OVIRTUAL uint32_t GetRemoteEndpoint() RR_OVERRIDE;
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE;
    RR_OVIRTUAL RR_SHARED_PTR<Transport> GetTransport() RR_OVERRIDE;

    bool IsHandshakeComplete();

  protected:
    RR_OVIRTUAL void BeginStreamOp(
        boost::string_ref command, const RR_SHARED_PTR<RRObject>& args,
        boost::function<void(const RR_SHARED_PTR<RRObject>&, const RR_SHARED_PTR<RobotRaconteurException>&)>&)
        RR_OVERRIDE;

    RR_OVIRTUAL RR_SHARED_PTR<RRObject> UnpackStreamOpResponse(
        const RR_INTRUSIVE_PTR<MessageEntry>& response, const RR_INTRUSIVE_PTR<MessageHeader>& header) RR_OVERRIDE;

    RR_OVIRTUAL RR_INTRUSIVE_PTR<MessageEntry> ProcessStreamOpRequest(
        const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header) RR_OVERRIDE;

    void StartControl2(const RR_SHARED_PTR<RRObject>& ret, const RR_SHARED_PTR<RobotRaconteurException>& err,
                       const boost::function<void(const RR_SHARED_PTR<ManagedConnectResult>&,
                                                  const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);

    void SendControlMessage(const RR_INTRUSIVE_PTR<MessageEntry>& entry);

    static void RequestTimeout(const RR_WEAK_PTR<ManagedTransportControl>& c, uint32_t requestid,
                               const boost::system::error_code& ec);

    void SendControlMessageDone(const RR_SHARED_PTR<RobotRaconteurException>& err);

    struct OutstandingRequest
    {
        boost::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&)>
            handler;
        RR_SHARED_PTR<boost::asio::deadline_timer> timer;
    };

    RR_WEAK_PTR<ManagedTransportImpl> impl;
    boost::mutex requests_lock;
    std::map<uint32_t, OutstandingRequest> requests;
    uint32_t next_requestid;
    bool requests_closed;
    bool handshake_complete;
};

// Information the broker attested about a data connection
struct ManagedConnectionInfo
{
    std::string mode;
    std::string scheme;
    uint64_t broker_connection_id;
    // Broker session that broker_connection_id belongs to
    std::string session;
    bool attested_verified;
    NodeID attested_nodeid;
    std::string attested_nodename;
    std::string attested_username;
    std::map<std::string, std::string> attrs;

    ManagedConnectionInfo() : broker_connection_id(0), attested_verified(false) {}
};

// Data connection
class ManagedTransportConnection : public ManagedTransportStreamBase
{
  public:
    ManagedTransportConnection(const RR_SHARED_PTR<ManagedTransportImpl>& impl,
                               const RR_SHARED_PTR<RobotRaconteurNode>& node, bool server, uint32_t local_endpoint,
                               const ManagedConnectionInfo& info);

    void AsyncAttachSocket(const RR_SHARED_PTR<ManagedSocket>& socket, const NodeID& target_nodeid,
                           const std::string& target_nodename,
                           const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& callback);

    RR_OVIRTUAL void MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE;
    RR_OVIRTUAL void Close() RR_OVERRIDE;
    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE;
    RR_OVIRTUAL uint32_t GetRemoteEndpoint() RR_OVERRIDE;
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE;
    RR_OVIRTUAL RR_SHARED_PTR<Transport> GetTransport() RR_OVERRIDE;

    const ManagedConnectionInfo& GetInfo() const { return info; }
    bool IsPeerVerified();
    std::map<std::string, std::string> GetAttributes();

  protected:
    RR_OVIRTUAL RR_INTRUSIVE_PTR<MessageEntry> ProcessStreamOpRequest(
        const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header) RR_OVERRIDE;

    // Server side: false if the broker attested a client NodeID and id is not it
    bool CheckClientNodeID(const NodeID& id);

    RR_WEAK_PTR<ManagedTransportImpl> impl;
    uint32_t m_RemoteEndpoint;
    uint32_t m_LocalEndpoint;
    boost::recursive_mutex close_lock;
    // Close() runs once. The socket's open state can't tell: the transport may close the socket
    // of an outgoing connection that is still attaching.
    bool closed;
    ManagedConnectionInfo info;
};

// Implementation of ManagedTransport
class ManagedTransportImpl : public RR_ENABLE_SHARED_FROM_THIS<ManagedTransportImpl>
{
  public:
    ManagedTransportImpl(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::vector<std::string>& schemes,
                         const std::map<std::string, std::string>& options);

    void Init(const RR_SHARED_PTR<ManagedTransport>& parent);

    RR_SHARED_PTR<RobotRaconteurNode> GetNode();
    RR_SHARED_PTR<ManagedTransport> GetParent();

    // Configuration
    std::string broker_address;
    bool use_fd;
    int64_t fd;
    bool fd_consumed;
    std::vector<std::string> requested_schemes;
    std::string token;
    bool role_client;
    bool role_server;
    std::string requested_nodename;
    std::string requested_nodeid;
    bool can_listen;
    int32_t reconnect_period;
    int32_t start_timeout;
    // Start() does not wait: connect in the background whenever the broker is there
    bool connect_in_background;

    // Control
    void AsyncStart(const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);
    void Close();
    bool IsBrokerConnected();
    bool IsExclusiveRequested();
    std::vector<std::string> GetSchemes();
    NodeID GetBrokerNodeID();
    std::string GetBrokerServiceURL(const std::string& service);
    bool IsClosed();

    void ControlClosed(const RR_SHARED_PTR<ManagedTransportControl>& control);
    RR_INTRUSIVE_PTR<MessageEntry> HandleControlRequest(const RR_SHARED_PTR<ManagedTransportControl>& control,
                                                        const RR_INTRUSIVE_PTR<MessageEntry>& request);
    // A response whose request has timed out. Reports the stream of a late connection response as
    // closed, because nothing will use it
    void LateResponse(const RR_SHARED_PTR<ManagedTransportControl>& control,
                      const RR_INTRUSIVE_PTR<MessageEntry>& response);

    // Connections
    void AsyncCreateTransportConnection(
        const std::string& url, const RR_SHARED_PTR<Endpoint>& e,
        const boost::function<void(const RR_SHARED_PTR<ITransportConnection>&,
                                   const RR_SHARED_PTR<RobotRaconteurException>&)>& handler);
    void register_transport(const RR_SHARED_PTR<ITransportConnection>& connection);
    void erase_transport(const RR_SHARED_PTR<ITransportConnection>& connection);
    void add_connection(const RR_SHARED_PTR<ManagedTransportConnection>& connection);
    RR_SHARED_PTR<ITransportConnection> GetConnection(uint32_t endpoint);
    RR_SHARED_PTR<ManagedTransportConnection> GetManagedConnection(uint32_t endpoint);
    // Close the live and pending streams with these ids, and refuse them for the rest of the
    // broker session
    void CloseConnectionsByBrokerId(const std::string& session, const std::set<uint64_t>& ids);
    // Tell the broker that a direct stream ended. Does nothing for relay streams, or if the control
    // link is down: ConnectionsResumed then covers it
    void ReportClosed(const ManagedConnectionInfo& info);
    void CloseAllConnections(bool direct_only);
    void PeriodicCleanupTask();

    RR_UNORDERED_MAP<uint32_t, RR_SHARED_PTR<ITransportConnection> > TransportConnections;
    boost::mutex TransportConnections_lock;

    // Discovery
    void AsyncGetDetectedNodes(
        const std::vector<std::string>& schemes,
        const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler, int32_t timeout);
    void LocalNodeServicesChanged();
    std::vector<std::string> GetServerListenUrls();
    bool CanConnectService(boost::string_ref url);

    // Connection url used for incoming messages
    std::string GetConnectionURL(const std::string& scheme);
    // scheme if the broker accepted it, otherwise the first accepted scheme
    std::string SelectAcceptedScheme(const std::string& scheme);

  protected:
    void StartConnect();
    void StartConnect2(const boost::system::error_code& ec, const RR_SHARED_PTR<ManagedSocket>& socket);
    void StartConnect3(const RR_SHARED_PTR<ManagedConnectResult>& res,
                       const RR_SHARED_PTR<RobotRaconteurException>& err,
                       const RR_SHARED_PTR<ManagedTransportControl>& control);
    void ConnectFailed(const RR_SHARED_PTR<RobotRaconteurException>& err);
    // Repeat the handshake after a short delay, because the broker registered an identity that the
    // node does not have. False if it can't be repeated
    bool RetryHandshake(const RR_SHARED_PTR<ManagedTransportControl>& control);
    void RetryHandshakeTimer(const boost::system::error_code& ec);
    void ScheduleReconnect();
    void ReconnectTimer(const boost::system::error_code& ec);
    void FireStartHandlers(const RR_SHARED_PTR<RobotRaconteurException>& err);

    // Outbound
    struct OutboundState;
    void Outbound_RequestDone(const RR_INTRUSIVE_PTR<MessageEntry>& ret,
                              const RR_SHARED_PTR<RobotRaconteurException>& err,
                              const RR_SHARED_PTR<OutboundState>& state);
    void Outbound_Dial(const RR_SHARED_PTR<OutboundState>& state);
    void Outbound_DialDone(const boost::system::error_code& ec, const RR_SHARED_PTR<OutboundState>& state,
                           const RR_SHARED_PTR<ManagedSocket>& socket);
    void Outbound_RetryTimer(const boost::system::error_code& ec, const RR_SHARED_PTR<OutboundState>& state,
                             const RR_SHARED_PTR<boost::asio::deadline_timer>& timer);
    void Outbound_PrefaceDone(const RR_SHARED_PTR<RobotRaconteurException>& err,
                              const RR_SHARED_PTR<OutboundState>& state, const RR_SHARED_PTR<ManagedSocket>& socket);
    void Outbound_Attached(const RR_SHARED_PTR<RobotRaconteurException>& err, const RR_SHARED_PTR<OutboundState>& state,
                           const RR_SHARED_PTR<ManagedTransportConnection>& connection);
    // post: queue the handler instead of calling it here (from Close(), whose caller may hold locks)
    void Outbound_Fail(const RR_SHARED_PTR<OutboundState>& state, const RR_SHARED_PTR<RobotRaconteurException>& err,
                       bool post = false);

    // Inbound
    struct InboundState;
    RR_INTRUSIVE_PTR<MessageEntry> Inbound_Request(const RR_INTRUSIVE_PTR<MessageEntry>& request);
    // Track the state and start the accept (direct) or the dial to data_address (relay)
    void Inbound_Start(const RR_SHARED_PTR<InboundState>& state, const std::string& data_address);
    void Inbound_Accepted(const boost::system::error_code& ec, const RR_SHARED_PTR<InboundState>& state,
                          const RR_SHARED_PTR<ManagedSocket>& socket);
    void Inbound_Timeout(const boost::system::error_code& ec, const RR_SHARED_PTR<InboundState>& state);
    void Inbound_PrefaceRead(const std::vector<uint8_t>& ticket, uint16_t status,
                             const RR_SHARED_PTR<RobotRaconteurException>& err,
                             const RR_SHARED_PTR<InboundState>& state, const RR_SHARED_PTR<ManagedSocket>& socket);
    void Inbound_ReplyWritten(const RR_SHARED_PTR<RobotRaconteurException>& err,
                              const RR_SHARED_PTR<InboundState>& state, const RR_SHARED_PTR<ManagedSocket>& socket,
                              bool ok);
    void Inbound_DialDone(const boost::system::error_code& ec, const RR_SHARED_PTR<InboundState>& state,
                          const RR_SHARED_PTR<ManagedSocket>& socket);
    void Inbound_PrefaceDone(const RR_SHARED_PTR<RobotRaconteurException>& err,
                             const RR_SHARED_PTR<InboundState>& state, const RR_SHARED_PTR<ManagedSocket>& socket);
    void Inbound_Attach(const RR_SHARED_PTR<InboundState>& state, const RR_SHARED_PTR<ManagedSocket>& socket);
    void Inbound_Cleanup(const RR_SHARED_PTR<InboundState>& state);

    // Discovery
    void QueryNodesDone(const RR_INTRUSIVE_PTR<MessageEntry>& ret, const RR_SHARED_PTR<RobotRaconteurException>& err,
                        const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler);

    RR_INTRUSIVE_PTR<MessageEntry> GetLocalNodeServicesRequest(const RR_INTRUSIVE_PTR<MessageEntry>& request);

    RR_SHARED_PTR<ManagedTransportControl> GetControl();

    // Broker session. BeginSession returns true if it is the one before
    bool BeginSession(RobotRaconteurNode* n, const std::string& session);
    std::string GetSession();
    bool IsRevoked(const ManagedConnectionInfo& info);
    void ReportClosed2(const ManagedConnectionInfo& info);
    void SendConnectionsResumed(const RR_SHARED_PTR<ManagedTransportControl>& control);
    void ConnectionsResumedDone(const RR_INTRUSIVE_PTR<MessageEntry>& ret,
                                const RR_SHARED_PTR<RobotRaconteurException>& err, const std::string& session);

    RR_WEAK_PTR<RobotRaconteurNode> node;
    RR_WEAK_PTR<ManagedTransport> parent;

    boost::mutex this_lock;
    bool closed;
    bool started;
    bool connecting;
    // Handshakes repeated since the last successful or failed connect
    int32_t handshake_retries;
    RR_SHARED_PTR<ManagedTransportControl> control;
    RR_SHARED_PTR<ManagedConnectResult> connect_result;
    std::list<boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> > start_handlers;
    RR_SHARED_PTR<boost::asio::deadline_timer> reconnect_timer;
    // Broker socket while the control link handshake runs, so Close() can abort it
    RR_SHARED_PTR<ManagedSocket> connect_socket;

    // A stream that attaches adds itself to all_connections and then checks IsRevoked().
    // Revocation records the ids and then looks for streams, so one of the two finds the other.
    boost::mutex session_lock;
    std::string broker_session;
    std::set<uint64_t> revoked_ids;
    std::list<uint64_t> revoked_order;

    boost::mutex connections_lock;
    std::list<RR_WEAK_PTR<ManagedTransportConnection> > all_connections;

    boost::mutex inbound_lock;
    std::list<RR_SHARED_PTR<InboundState> > inbound_pending;

    // Outgoing connections until they attach or fail, so Close() can abort them
    boost::mutex outbound_lock;
    std::list<RR_SHARED_PTR<OutboundState> > outbound_pending;
    void Outbound_Remove(const RR_SHARED_PTR<OutboundState>& state);

  public:
    // Process-wide registry of live instances. It refuses overlapping schemes on the same node only:
    // each node in the process has its own instances. It is static because RobotRaconteurNode does
    // not expose its transports and can't get new members (ABI).
    static void RegisterInstance(const RR_SHARED_PTR<ManagedTransportImpl>& impl);
    static void UnregisterInstance(const ManagedTransportImpl* impl);

  private:
    static std::list<RR_WEAK_PTR<ManagedTransportImpl> > instances;
    static boost::mutex instances_lock;
};

} // namespace detail
} // namespace RobotRaconteur
