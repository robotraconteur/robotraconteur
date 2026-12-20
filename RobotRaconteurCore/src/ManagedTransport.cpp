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

#include "boost_asio_win_unix_sockets_backport.h"

#ifdef ROBOTRACONTEUR_CORE_USE_STDAFX
#include "stdafx.h"
#endif

#include "ManagedTransport_private.h"
#include "RobotRaconteur/Client.h"
#include "RobotRaconteur/Service.h"
#include "RobotRaconteur/ServiceIndexer.h"
#include "RobotRaconteur/StringTable.h"
#include "RobotRaconteur/Discovery.h"

#include <boost/algorithm/string.hpp>
#include <boost/bind/placeholders.hpp>
#include <boost/foreach.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/range/adaptors.hpp>
#include <boost/range/algorithm.hpp>
#include <boost/regex.hpp>

#ifndef ROBOTRACONTEUR_WINDOWS
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace RobotRaconteur
{
namespace detail
{

// Revoked connection ids remembered per broker session
static const size_t MANAGED_TRANSPORT_MAX_REVOKED_IDS = 4096;

static void ManagedTransport_ignore_response(const RR_INTRUSIVE_PTR<MessageEntry>& ret,
                                             const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    RR_UNUSED(ret);
    RR_UNUSED(err);
}

// ---------------------------------------------------------------------------
// ManagedSocket, ManagedAcceptor
// ---------------------------------------------------------------------------

ManagedSocket::ManagedSocket(const RR_SHARED_PTR<RobotRaconteurNode>& node)
    : node(node), socket(new ManagedTransport_socket(node->GetThreadPool()->get_io_context())), closed(false)
{}

ManagedSocket::ManagedSocket(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                             const RR_SHARED_PTR<ManagedTransport_socket>& socket)
    : node(node), socket(socket), closed(false)
{}

void ManagedSocket::Assign(int fd)
{
#ifdef ROBOTRACONTEUR_WINDOWS
    RR_UNUSED(fd);
    throw NotImplementedException("ManagedTransport inherited sockets are not supported on Windows");
#else
    boost::mutex::scoped_lock l(lock);
    if (closed)
    {
        ::close(fd);
        throw ConnectionException("ManagedTransport socket has been closed");
    }
    socket->assign(boost::asio::local::stream_protocol(), fd);
#endif
}

bool ManagedSocket::AsyncConnect(const std::string& path, const connect_handler& handler)
{
    boost::asio::local::stream_protocol::endpoint ep(path);
    boost::mutex::scoped_lock l(lock);
    if (closed)
    {
        return RobotRaconteurNode::TryPostToThreadPool(
            node, boost::bind(handler, boost::system::error_code(boost::asio::error::operation_aborted)), true);
    }
    return RobotRaconteurNode::asio_async_connect(node, socket, ep, handler);
}

bool ManagedSocket::PostAborted(const io_handler& handler)
{
    return RobotRaconteurNode::TryPostToThreadPool(
        node, boost::bind(handler, boost::system::error_code(boost::asio::error::operation_aborted), 0), true);
}

bool ManagedSocket::AsyncReadSome(mutable_buffers& b, const io_handler& handler)
{
    boost::mutex::scoped_lock l(lock);
    if (closed)
        return PostAborted(handler);
    return RobotRaconteurNode::asio_async_read_some(node, socket, b, handler);
}

bool ManagedSocket::AsyncWriteSome(const_buffers& b, const io_handler& handler)
{
    boost::mutex::scoped_lock l(lock);
    if (closed)
        return PostAborted(handler);
    return RobotRaconteurNode::asio_async_write_some(node, socket, b, handler);
}

bool ManagedSocket::AsyncRead(void* data, size_t len, const io_handler& handler)
{
    return ReadMore(static_cast<uint8_t*>(data), len, 0, handler);
}

bool ManagedSocket::AsyncWrite(const void* data, size_t len, const io_handler& handler)
{
    return WriteMore(static_cast<const uint8_t*>(data), len, 0, handler);
}

bool ManagedSocket::ReadMore(uint8_t* data, size_t len, size_t done, const io_handler& handler)
{
    mutable_buffers b;
    b.push_back(boost::asio::mutable_buffer(data + done, len - done));
    boost::mutex::scoped_lock l(lock);
    if (closed)
    {
        // Report the bytes already read, as asio does on error
        return RobotRaconteurNode::TryPostToThreadPool(
            node, boost::bind(handler, boost::system::error_code(boost::asio::error::operation_aborted), done), true);
    }
    return RobotRaconteurNode::asio_async_read_some(node, socket, b,
                                                    boost::bind(&ManagedSocket::ReadDone, shared_from_this(), data, len,
                                                                done, handler, boost::asio::placeholders::error,
                                                                boost::asio::placeholders::bytes_transferred));
}

void ManagedSocket::ReadDone(uint8_t* data, size_t len, size_t done, const io_handler& handler,
                             const boost::system::error_code& ec, size_t n)
{
    done += n;
    if (ec || done >= len)
    {
        handler(ec, done);
        return;
    }
    if (!ReadMore(data, len, done, handler))
    {
        handler(boost::asio::error::operation_aborted, done);
    }
}

bool ManagedSocket::WriteMore(const uint8_t* data, size_t len, size_t done, const io_handler& handler)
{
    const_buffers b;
    b.push_back(boost::asio::const_buffer(data + done, len - done));
    boost::mutex::scoped_lock l(lock);
    if (closed)
    {
        return RobotRaconteurNode::TryPostToThreadPool(
            node, boost::bind(handler, boost::system::error_code(boost::asio::error::operation_aborted), done), true);
    }
    return RobotRaconteurNode::asio_async_write_some(node, socket, b,
                                                     boost::bind(&ManagedSocket::WriteDone, shared_from_this(), data,
                                                                 len, done, handler, boost::asio::placeholders::error,
                                                                 boost::asio::placeholders::bytes_transferred));
}

void ManagedSocket::WriteDone(const uint8_t* data, size_t len, size_t done, const io_handler& handler,
                              const boost::system::error_code& ec, size_t n)
{
    done += n;
    if (ec || done >= len)
    {
        handler(ec, done);
        return;
    }
    if (!WriteMore(data, len, done, handler))
    {
        handler(boost::asio::error::operation_aborted, done);
    }
}

bool ManagedSocket::Close()
{
    boost::mutex::scoped_lock l(lock);
    closed = true;
    if (!socket->is_open())
        return false;
    boost::system::error_code ec;
    socket->close(ec);
    return true;
}

bool ManagedSocket::IsOpen()
{
    boost::mutex::scoped_lock l(lock);
    return socket->is_open();
}

int ManagedSocket::NativeHandle()
{
    boost::mutex::scoped_lock l(lock);
    return static_cast<int>(socket->native_handle());
}

ManagedAcceptor::ManagedAcceptor(const RR_SHARED_PTR<RobotRaconteurNode>& node)
    : node(node), acceptor(new ManagedTransport_acceptor(node->GetThreadPool()->get_io_context()))
{}

void ManagedAcceptor::Listen(const std::string& path, int backlog)
{
    boost::mutex::scoped_lock l(lock);
    acceptor->open();
    acceptor->bind(boost::asio::local::stream_protocol::endpoint(path));
#ifndef ROBOTRACONTEUR_WINDOWS
    chmod(path.c_str(), S_IRUSR | S_IWUSR);
#endif
    acceptor->listen(backlog);
}

bool ManagedAcceptor::AsyncAccept(const RR_SHARED_PTR<ManagedSocket>& peer,
                                  const ManagedSocket::connect_handler& handler)
{
    boost::mutex::scoped_lock l(lock);
    boost::mutex::scoped_lock l2(peer->lock);
    return RobotRaconteurNode::asio_async_accept(node, acceptor, *peer->socket, handler);
}

void ManagedAcceptor::Close()
{
    boost::mutex::scoped_lock l(lock);
    boost::system::error_code ec;
    acceptor->close(ec);
}

// ---------------------------------------------------------------------------
// ManagedTransportUtil
// ---------------------------------------------------------------------------

namespace ManagedTransportUtil
{

bool DecodeTicket(boost::string_ref hex, std::vector<uint8_t>& out)
{
    out.clear();
    if (hex.size() % 2 != 0)
        return false;
    if (hex.size() / 2 < MIN_TICKET_LEN || hex.size() / 2 > MAX_TICKET_LEN)
        return false;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2)
    {
        uint8_t v = 0;
        for (size_t j = 0; j < 2; j++)
        {
            char c = hex[i + j];
            uint8_t d = 0;
            if (c >= '0' && c <= '9')
                d = static_cast<uint8_t>(c - '0');
            else if (c >= 'a' && c <= 'f')
                d = static_cast<uint8_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                d = static_cast<uint8_t>(c - 'A' + 10);
            else
            {
                out.clear();
                return false;
            }
            v = static_cast<uint8_t>((v << 4) | d);
        }
        out.push_back(v);
    }
    return true;
}

std::string EncodeTicket(const std::vector<uint8_t>& ticket)
{
    static const char* digits = "0123456789abcdef";
    std::string o;
    o.reserve(ticket.size() * 2);
    for (size_t i = 0; i < ticket.size(); i++)
    {
        o.push_back(digits[(ticket[i] >> 4) & 0xF]);
        o.push_back(digits[ticket[i] & 0xF]);
    }
    return o;
}

std::string NewTicket(RobotRaconteurNode* node, size_t len)
{
    std::vector<uint32_t> r = node->GetRandomInts<uint32_t>(len, 0, 0xFF);
    std::vector<uint8_t> t(len);
    for (size_t i = 0; i < len; i++)
    {
        t[i] = static_cast<uint8_t>(r[i]);
    }
    return EncodeTicket(t);
}

bool ConstantTimeEqual(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
{
    if (a.size() != b.size())
        return false;
    volatile uint8_t r = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        r = static_cast<uint8_t>(r | (a[i] ^ b[i]));
    }
    return r == 0;
}

uint32_t GetCapabilityPage(const std::vector<uint32_t>& caps, uint32_t page)
{
    uint32_t bits = 0;
    for (std::vector<uint32_t>::const_iterator e = caps.begin(); e != caps.end(); ++e)
    {
        if ((*e & TransportCapabilityCode_PAGE_MASK) == page)
            bits |= (*e & ~TransportCapabilityCode_PAGE_MASK);
    }
    return bits;
}

uint32_t SelectHighestVersion(uint32_t versions)
{
    for (int i = 31; i >= 0; i--)
    {
        uint32_t b = static_cast<uint32_t>(1) << i;
        if (versions & b)
            return b;
    }
    return 0;
}

bool IsSingleBit(uint32_t v) { return v != 0 && (v & (v - 1)) == 0; }

static void write_u16(std::vector<uint8_t>& b, uint16_t v)
{
    b.push_back(static_cast<uint8_t>(v & 0xFF));
    b.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

static uint16_t read_u16(const uint8_t* b) { return static_cast<uint16_t>(b[0] | (static_cast<uint16_t>(b[1]) << 8)); }

std::vector<uint8_t> EncodePreface(const std::vector<uint8_t>& ticket)
{
    std::vector<uint8_t> o;
    o.insert(o.end(), PREFACE_MAGIC.begin(), PREFACE_MAGIC.end());
    write_u16(o, SUPPORTED_PREFACE_VERSIONS);
    write_u16(o, static_cast<uint16_t>(ticket.size()));
    o.insert(o.end(), ticket.begin(), ticket.end());
    return o;
}

std::vector<uint8_t> EncodePrefaceReply(uint16_t status)
{
    std::vector<uint8_t> o;
    o.insert(o.end(), PREFACE_MAGIC.begin(), PREFACE_MAGIC.end());
    // V1 is the only version, so an accepted preface always selected it
    write_u16(o, status == PrefaceStatus_OK ? PREFACE_V1 : SUPPORTED_PREFACE_VERSIONS);
    write_u16(o, status);
    return o;
}

// Preface operation state shared by the async steps. The timer closes the socket on expiry, and
// a node shutdown listener closes it on shutdown; either aborts any outstanding read or write.
// The shutdown listener is needed because node shutdown stops the thread pool right after the
// listeners run, before a cancelled timer's handler could close the socket.
class PrefaceOp : public RR_ENABLE_SHARED_FROM_THIS<PrefaceOp>
{
  public:
    RR_WEAK_PTR<RobotRaconteurNode> node;
    RR_SHARED_PTR<ManagedSocket> socket;
    RR_SHARED_PTR<boost::asio::deadline_timer> timer;
    RobotRaconteurNode::shutdown_listener_connection shutdown_connection;
    std::vector<uint8_t> write_buf;
    boost::array<uint8_t, PREFACE_HEADER_SIZE> read_header;
    std::vector<uint8_t> ticket;
    boost::mutex lock;
    bool done;
    bool timed_out;
    bool aborted;

    boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> client_handler;
    boost::function<void(const std::vector<uint8_t>&, uint16_t, const RR_SHARED_PTR<RobotRaconteurException>&)>
        server_handler;

    PrefaceOp() : read_header(), done(false), timed_out(false), aborted(false) {}

    void StartTimer(int32_t timeout_ms)
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
        if (!n)
            throw InvalidOperationException("Node has been released");
        // Throws if the node is already shutting down
        shutdown_connection = n->AddShutdownListener(
            boost::signals2::signal<void()>::slot_type(boost::bind(&PrefaceOp::NodeShutdown, this))
                .track(shared_from_this()));
        bool started = false;
        {
            // Finish() cancels the timer under lock on a pool thread, so Shutdown() must take lock too. The handler
            // holds this op, which keeps lock alive for the node shutdown listener
            boost::mutex::scoped_lock l(lock);
            timer = RR_SHARED_PTR<boost::asio::deadline_timer>(
                new boost::asio::deadline_timer(n->GetThreadPool()->get_io_context()));
            timer->expires_from_now(boost::posix_time::milliseconds(timeout_ms));
            started = RobotRaconteurNode::asio_async_wait(
                node, timer, lock,
                boost::bind(&PrefaceOp::Timeout, shared_from_this(), boost::asio::placeholders::error));
        }
        if (!started)
        {
            shutdown_connection.disconnect();
            throw InvalidOperationException("Node has been released");
        }
    }

    void Timeout(const boost::system::error_code& ec)
    {
        // Cancelled by Finish() or by node shutdown, which NodeShutdown() handles
        if (ec == boost::asio::error::operation_aborted)
            return;
        boost::mutex::scoped_lock l(lock);
        if (done)
            return;
        timed_out = true;
        socket->Close();
    }

    // Runs on the thread calling RobotRaconteurNode::Shutdown(), while the thread pool still runs
    void NodeShutdown()
    {
        boost::mutex::scoped_lock l(lock);
        if (done)
            return;
        aborted = true;
        socket->Close();
    }

    // The first read or write could not start: the node has been released
    void StartFailed()
    {
        Finish();
        throw InvalidOperationException("Node has been released");
    }

    bool Finish()
    {
        boost::mutex::scoped_lock l(lock);
        if (done)
            return false;
        done = true;
        if (timer)
        {
            boost::system::error_code ec;
            timer->cancel(ec);
        }
        shutdown_connection.disconnect();
        return true;
    }

    RR_SHARED_PTR<RobotRaconteurException> IOError(const boost::system::error_code& ec) const
    {
        if (timed_out)
        {
            return RR_MAKE_SHARED<ConnectionException>("ManagedTransport preface timed out");
        }
        if (aborted)
        {
            return RR_MAKE_SHARED<OperationAbortedException>("ManagedTransport preface aborted");
        }
        return RR_MAKE_SHARED<ConnectionException>("ManagedTransport preface failed: " + ec.message());
    }

    // Client side
    void ClientWritten(const boost::system::error_code& ec, size_t)
    {
        if (ec)
        {
            ClientFail(IOError(ec));
            return;
        }
        if (!socket->AsyncRead(read_header.data(), PREFACE_HEADER_SIZE,
                               boost::bind(&PrefaceOp::ClientRead, shared_from_this(), boost::asio::placeholders::error,
                                           boost::asio::placeholders::bytes_transferred)))
        {
            ClientFail(RR_MAKE_SHARED<OperationAbortedException>("ManagedTransport preface aborted"));
        }
    }

    void ClientRead(const boost::system::error_code& ec, size_t)
    {
        if (ec)
        {
            ClientFail(IOError(ec));
            return;
        }
        if (memcmp(read_header.data(), PREFACE_MAGIC.data(), 4) != 0)
        {
            ClientFail(RR_MAKE_SHARED<ProtocolException>("ManagedTransport invalid preface reply"));
            return;
        }
        uint16_t status = read_u16(read_header.data() + 6);
        if (status != PrefaceStatus_OK)
        {
            std::string reason;
            switch (status)
            {
            case PrefaceStatus_BadTicket:
                reason = "invalid ticket";
                break;
            case PrefaceStatus_UnsupportedVersion:
                reason = "unsupported version";
                break;
            case PrefaceStatus_Expired:
                reason = "ticket expired";
                break;
            default:
                reason = "error " + boost::lexical_cast<std::string>(status);
                break;
            }
            ClientFail(RR_MAKE_SHARED<ConnectionException>("ManagedTransport connection refused: " + reason));
            return;
        }
        uint16_t version = read_u16(read_header.data() + 4);
        if (!IsSingleBit(version) || !(version & SUPPORTED_PREFACE_VERSIONS))
        {
            ClientFail(RR_MAKE_SHARED<ProtocolException>("ManagedTransport invalid preface reply version"));
            return;
        }
        if (!Finish())
            return;
        boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        h.swap(client_handler);
        h(RR_SHARED_PTR<RobotRaconteurException>());
    }

    void ClientFail(const RR_SHARED_PTR<RobotRaconteurException>& err)
    {
        if (!Finish())
            return;
        socket->Close();
        boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        h.swap(client_handler);
        h(err);
    }

    // Server side
    void ServerHeaderRead(const boost::system::error_code& ec, size_t)
    {
        if (ec)
        {
            ServerFail(IOError(ec));
            return;
        }
        if (memcmp(read_header.data(), PREFACE_MAGIC.data(), 4) != 0)
        {
            ServerDone(PrefaceStatus_Malformed);
            return;
        }
        uint16_t versions = read_u16(read_header.data() + 4);
        uint16_t len = read_u16(read_header.data() + 6);
        // The ticket layout is the same in every version, so only the selected version matters
        if (SelectHighestVersion(versions & SUPPORTED_PREFACE_VERSIONS) == 0)
        {
            ServerDone(PrefaceStatus_UnsupportedVersion);
            return;
        }
        if (len < MIN_TICKET_LEN || len > MAX_TICKET_LEN)
        {
            ServerDone(PrefaceStatus_Malformed);
            return;
        }
        ticket.resize(len);
        if (!socket->AsyncRead(&ticket[0], ticket.size(),
                               boost::bind(&PrefaceOp::ServerTicketRead, shared_from_this(),
                                           boost::asio::placeholders::error,
                                           boost::asio::placeholders::bytes_transferred)))
        {
            ServerFail(RR_MAKE_SHARED<OperationAbortedException>("ManagedTransport preface aborted"));
        }
    }

    void ServerTicketRead(const boost::system::error_code& ec, size_t)
    {
        if (ec)
        {
            ServerFail(IOError(ec));
            return;
        }
        ServerDone(PrefaceStatus_OK);
    }

    void ServerDone(uint16_t status)
    {
        if (!Finish())
            return;
        boost::function<void(const std::vector<uint8_t>&, uint16_t, const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        h.swap(server_handler);
        h(ticket, status, RR_SHARED_PTR<RobotRaconteurException>());
    }

    void ServerFail(const RR_SHARED_PTR<RobotRaconteurException>& err)
    {
        if (!Finish())
            return;
        socket->Close();
        boost::function<void(const std::vector<uint8_t>&, uint16_t, const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        h.swap(server_handler);
        h(std::vector<uint8_t>(), 0, err);
    }

    // Reply write
    void ReplyWritten(const boost::system::error_code& ec, size_t)
    {
        if (ec)
        {
            ClientFail(IOError(ec));
            return;
        }
        if (!Finish())
            return;
        boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        h.swap(client_handler);
        h(RR_SHARED_PTR<RobotRaconteurException>());
    }
};

void AsyncClientPreface(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<ManagedSocket>& socket,
                        const std::vector<uint8_t>& ticket, int32_t timeout_ms,
                        const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    RR_SHARED_PTR<PrefaceOp> op = RR_MAKE_SHARED<PrefaceOp>();
    op->node = node;
    op->socket = socket;
    op->client_handler = handler;
    op->write_buf = EncodePreface(ticket);
    op->StartTimer(timeout_ms);
    if (!socket->AsyncWrite(&op->write_buf[0], op->write_buf.size(),
                            boost::bind(&PrefaceOp::ClientWritten, op, boost::asio::placeholders::error,
                                        boost::asio::placeholders::bytes_transferred)))
    {
        op->StartFailed();
    }
}

void AsyncServerReadPreface(const RR_SHARED_PTR<RobotRaconteurNode>& node, const RR_SHARED_PTR<ManagedSocket>& socket,
                            int32_t timeout_ms,
                            const boost::function<void(const std::vector<uint8_t>&, uint16_t,
                                                       const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    RR_SHARED_PTR<PrefaceOp> op = RR_MAKE_SHARED<PrefaceOp>();
    op->node = node;
    op->socket = socket;
    op->server_handler = handler;
    op->StartTimer(timeout_ms);
    if (!socket->AsyncRead(op->read_header.data(), PREFACE_HEADER_SIZE,
                           boost::bind(&PrefaceOp::ServerHeaderRead, op, boost::asio::placeholders::error,
                                       boost::asio::placeholders::bytes_transferred)))
    {
        op->StartFailed();
    }
}

void AsyncServerWritePrefaceReply(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                  const RR_SHARED_PTR<ManagedSocket>& socket, uint16_t status,
                                  const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    RR_SHARED_PTR<PrefaceOp> op = RR_MAKE_SHARED<PrefaceOp>();
    op->node = node;
    op->socket = socket;
    op->client_handler = handler;
    op->write_buf = EncodePrefaceReply(status);
    op->StartTimer(5000);
    if (!socket->AsyncWrite(&op->write_buf[0], op->write_buf.size(),
                            boost::bind(&PrefaceOp::ReplyWritten, op, boost::asio::placeholders::error,
                                        boost::asio::placeholders::bytes_transferred)))
    {
        op->StartFailed();
    }
}

bool IsRetryableConnectError(const boost::system::error_code& ec)
{
#ifdef ROBOTRACONTEUR_WINDOWS
    // AF_UNIX on Windows reports a missing socket file as a refused connection or a missing file or path
    if (ec.value() == WSAECONNREFUSED || ec.value() == WSAEWOULDBLOCK || ec.value() == ERROR_FILE_NOT_FOUND ||
        ec.value() == ERROR_PATH_NOT_FOUND || ec.value() == WSAENETDOWN)
    {
        return true;
    }
#endif
    return ec == boost::asio::error::connection_refused || ec == boost::asio::error::try_again ||
           ec == boost::asio::error::would_block || ec == boost::system::errc::no_such_file_or_directory;
}

void AddString(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, boost::string_ref value)
{
    e->AddElement(name, stringToRRArray(value));
}

std::string GetString(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, boost::string_ref default_value)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return default_value.to_string();
    return RRArrayToString(el->CastData<RRArray<char> >());
}

bool HasElement(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    return e->TryFindElement(name, el);
}

void AddUInt32(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint32_t value)
{
    e->AddElement(name, ScalarToRRArray<uint32_t>(value));
}

uint32_t GetUInt32(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint32_t default_value)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return default_value;
    return RRArrayToScalar<uint32_t>(el->CastData<RRArray<uint32_t> >());
}

void AddUInt32Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, const std::vector<uint32_t>& value)
{
    e->AddElement(name, VectorToRRArray<uint32_t>(value));
}

std::vector<uint32_t> GetUInt32Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return std::vector<uint32_t>();
    return RRArrayToVector<uint32_t>(rr_null_check(el->CastData<RRArray<uint32_t> >()));
}

void AddUInt64(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint64_t value)
{
    e->AddElement(name, ScalarToRRArray<uint64_t>(value));
}

uint64_t GetUInt64(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, uint64_t default_value)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return default_value;
    return RRArrayToScalar<uint64_t>(el->CastData<RRArray<uint64_t> >());
}

void AddUInt64Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name, const std::vector<uint64_t>& value)
{
    e->AddElement(name, VectorToRRArray<uint64_t>(value));
}

std::vector<uint64_t> GetUInt64Array(const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name)
{
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return std::vector<uint64_t>();
    return RRArrayToVector<uint64_t>(rr_null_check(el->CastData<RRArray<uint64_t> >()));
}

void AddStringList(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                   const std::vector<std::string>& value)
{
    RR_INTRUSIVE_PTR<RRList<RRArray<char> > > l = AllocateEmptyRRList<RRArray<char> >();
    BOOST_FOREACH (const std::string& s, value)
    {
        l->push_back(stringToRRArray(s));
    }
    e->AddElement(name, node->PackListType<RRArray<char> >(l));
}

std::vector<std::string> GetStringList(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e,
                                       boost::string_ref name)
{
    std::vector<std::string> o;
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return o;
    RR_INTRUSIVE_PTR<RRList<RRArray<char> > > l =
        node->UnpackListType<RRArray<char> >(el->CastDataToNestedList(DataTypes_list_t));
    if (!l)
        return o;
    for (RRList<RRArray<char> >::iterator it = l->begin(); it != l->end(); ++it)
    {
        o.push_back(RRArrayToString(*it));
    }
    return o;
}

void AddStringMap(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e, boost::string_ref name,
                  const std::map<std::string, std::string>& value)
{
    RR_INTRUSIVE_PTR<RRMap<std::string, RRArray<char> > > m = AllocateEmptyRRMap<std::string, RRArray<char> >();
    for (std::map<std::string, std::string>::const_iterator it = value.begin(); it != value.end(); ++it)
    {
        m->insert(std::make_pair(it->first, stringToRRArray(it->second)));
    }
    e->AddElement(name, node->PackMapType<std::string, RRArray<char> >(m));
}

std::map<std::string, std::string> GetStringMap(RobotRaconteurNode* node, const RR_INTRUSIVE_PTR<MessageEntry>& e,
                                                boost::string_ref name)
{
    std::map<std::string, std::string> o;
    RR_INTRUSIVE_PTR<MessageElement> el;
    if (!e->TryFindElement(name, el))
        return o;
    RR_INTRUSIVE_PTR<RRMap<std::string, RRArray<char> > > m =
        node->UnpackMapType<std::string, RRArray<char> >(el->CastDataToNestedList(DataTypes_dictionary_t));
    if (!m)
        return o;
    for (RRMap<std::string, RRArray<char> >::iterator it = m->begin(); it != m->end(); ++it)
    {
        o.insert(std::make_pair(it->first, RRArrayToString(it->second)));
    }
    return o;
}

void SetEntryError(const RR_INTRUSIVE_PTR<MessageEntry>& e, MessageErrorType err, boost::string_ref errorname,
                   boost::string_ref errorstring)
{
    e->elements.clear();
    e->Error = err;
    e->AddElement("errorname", stringToRRArray(errorname));
    e->AddElement("errorstring", stringToRRArray(errorstring));
}

bool IsValidScheme(boost::string_ref scheme)
{
    static const boost::regex r("^[a-z][a-z0-9\\+\\.\\-]*$");
    return boost::regex_match(scheme.begin(), scheme.end(), r);
}

bool IsReservedScheme(boost::string_ref scheme)
{
    // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
    static const char* reserved[] = {"rr+local", "rr+tcp", "rrs+tcp", "rr+ws",        "rrs+ws",  "rr+wss",   "rrs+wss",
                                     "rr+intra", "rr+usb", "rr+pci",  "rr+bluetooth", "rr+quic", "rrs+quic", "tcp"};
    for (size_t i = 0; i < sizeof(reserved) / sizeof(reserved[0]); i++)
    {
        if (scheme == reserved[i])
            return true;
    }
    return false;
}

std::string JoinSchemes(const std::vector<std::string>& schemes) { return boost::join(schemes, ","); }

} // namespace ManagedTransportUtil

using namespace ManagedTransportUtil;

// ---------------------------------------------------------------------------
// ManagedTransportStreamBase
// ---------------------------------------------------------------------------

ManagedTransportStreamBase::ManagedTransportStreamBase(const RR_SHARED_PTR<RobotRaconteurNode>& node)
    : ASIOStreamBaseTransport(node)
{}

void ManagedTransportStreamBase::async_write_some(
    const_buffers& b,
    const boost::function<void(const boost::system::error_code& error, size_t bytes_transferred)>& handler)
{
    RR_SHARED_PTR<ManagedSocket> s;
    {
        boost::mutex::scoped_lock lock(socket_lock);
        s = socket;
    }
    if (!s)
    {
        RobotRaconteurNode::TryPostToThreadPool(
            node, boost::bind(handler, boost::system::error_code(boost::asio::error::bad_descriptor), 0));
        return;
    }
    s->AsyncWriteSome(b, handler);
}

void ManagedTransportStreamBase::async_read_some(
    mutable_buffers& b,
    const boost::function<void(const boost::system::error_code& error, size_t bytes_transferred)>& handler)
{
    RR_SHARED_PTR<ManagedSocket> s;
    {
        boost::mutex::scoped_lock lock(socket_lock);
        s = socket;
    }
    if (!s)
    {
        RobotRaconteurNode::TryPostToThreadPool(
            node, boost::bind(handler, boost::system::error_code(boost::asio::error::bad_descriptor), 0));
        return;
    }
    s->AsyncReadSome(b, handler);
}

size_t ManagedTransportStreamBase::available() { return 0; }

void ManagedTransportStreamBase::CloseSocket()
{
    RR_SHARED_PTR<ManagedSocket> s;
    {
        boost::mutex::scoped_lock lock(socket_lock);
        s = socket;
    }
    if (s)
        s->Close();
}

// ---------------------------------------------------------------------------
// ManagedTransportControl
// ---------------------------------------------------------------------------

ManagedTransportControl::ManagedTransportControl(const RR_SHARED_PTR<ManagedTransportImpl>& impl,
                                                 const RR_SHARED_PTR<RobotRaconteurNode>& node)
    : ManagedTransportStreamBase(node)
{
    this->impl = impl;
    next_requestid = 0;
    requests_closed = false;
    handshake_complete = false;
    // The broker closes the socket if the member exits. Heartbeats detect a hung broker.
    this->HeartbeatPeriod = 5000;
    this->ReceiveTimeout = 30000;
    // GetLocalNodeServices responses can be large
    this->max_message_size = 12 * 1024 * 1024;
    this->disable_message4 = true;
    this->disable_string_table = true;
}

void ManagedTransportControl::AsyncStartControl(
    const RR_SHARED_PTR<ManagedSocket>& socket, const RR_SHARED_PTR<ManagedConnectArgs>& args,
    const boost::function<void(const RR_SHARED_PTR<ManagedConnectResult>&,
                               const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    {
        boost::mutex::scoped_lock lock(socket_lock);
        this->socket = socket;
    }
    this->server = false;
    string_table4 = RR_MAKE_SHARED<detail::StringTable>(false);
    heartbeat_timer = RR_SHARED_PTR<boost::asio::deadline_timer>(new boost::asio::deadline_timer(_io_context));
    {
        boost::mutex::scoped_lock lock(recv_lock);
        BeginReceiveMessage1();
    }

    boost::function<void(const RR_SHARED_PTR<RRObject>&, const RR_SHARED_PTR<RobotRaconteurException>&)> cb =
        boost::bind(&ManagedTransportControl::StartControl2,
                    RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1),
                    RR_BOOST_PLACEHOLDERS(_2), handler);
    AsyncStreamOp("ManagedConnect", args, cb);
}

void ManagedTransportControl::StartControl2(
    const RR_SHARED_PTR<RRObject>& ret, const RR_SHARED_PTR<RobotRaconteurException>& err,
    const boost::function<void(const RR_SHARED_PTR<ManagedConnectResult>&,
                               const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    if (err)
    {
        handler(RR_SHARED_PTR<ManagedConnectResult>(), err);
        return;
    }

    RR_SHARED_PTR<ManagedConnectResult> res = RR_DYNAMIC_POINTER_CAST<ManagedConnectResult>(ret);
    if (!res)
    {
        handler(RR_SHARED_PTR<ManagedConnectResult>(),
                RR_MAKE_SHARED<ProtocolException>("ManagedTransport invalid handshake response"));
        return;
    }

    {
        boost::mutex::scoped_lock lock(requests_lock);
        handshake_complete = true;
    }

    {
        boost::mutex::scoped_lock lock(heartbeat_timer_lock);
        if (heartbeat_timer)
        {
            heartbeat_timer->expires_from_now(boost::posix_time::milliseconds(400));
            // heartbeat_timer_func() re-arms this timer on a pool thread under heartbeat_timer_lock, so Shutdown()
            // must take it too to cancel the timer
            RobotRaconteurNode::asio_async_wait(
                node, heartbeat_timer, heartbeat_timer_lock,
                boost::bind(&ManagedTransportControl::heartbeat_timer_func,
                            RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()),
                            boost::asio::placeholders::error));
        }
    }

    handler(res, RR_SHARED_PTR<RobotRaconteurException>());
}

bool ManagedTransportControl::IsHandshakeComplete()
{
    boost::mutex::scoped_lock lock(requests_lock);
    return handshake_complete && !requests_closed;
}

void ManagedTransportControl::BeginStreamOp(
    boost::string_ref command, const RR_SHARED_PTR<RRObject>& args,
    boost::function<void(const RR_SHARED_PTR<RRObject>&, const RR_SHARED_PTR<RobotRaconteurException>&)>& callback)
{
    if (command != "ManagedConnect")
    {
        ASIOStreamBaseTransport::BeginStreamOp(command, args, callback);
        return;
    }

    // The node may not have an identity yet: the broker can assign one. Do not call NodeID() or
    // NodeName(), they would assign defaults.
    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    RR_SHARED_PTR<ManagedConnectArgs> a = RR_DYNAMIC_POINTER_CAST<ManagedConnectArgs>(args);
    if (!a)
        throw InvalidArgumentException("Invalid ManagedConnect arguments");

    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->header = CreateMessageHeader();
    NodeID my_nodeid;
    if (n->TryGetNodeID(my_nodeid))
    {
        m->header->SenderNodeID = my_nodeid;
    }
    std::string my_nodename;
    if (n->TryGetNodeName(my_nodename))
    {
        m->header->SenderNodeName = my_nodename;
    }

    RR_INTRUSIVE_PTR<MessageEntry> mm = CreateMessageEntry(MessageEntryType_StreamOp, command);
    AddStringList(n.get(), mm, "schemes", a->schemes);
    AddString(mm, "role", a->role);
    if (!a->token.empty())
        AddString(mm, "token", a->token);
    if (!a->nodeid.empty())
        AddString(mm, "nodeid", a->nodeid);
    if (!a->nodename.empty())
        AddString(mm, "nodename", a->nodename);
    std::vector<uint32_t> caps;
    caps.push_back(CAPABILITY_CONTROL_PAGE | SUPPORTED_CONTROL_VERSIONS);
    if (a->member_capabilities != 0)
        caps.push_back(CAPABILITY_MEMBER_PAGE | a->member_capabilities);
    AddUInt32Array(mm, "capabilities", caps);
#ifndef ROBOTRACONTEUR_WINDOWS
    AddUInt32(mm, "pid", static_cast<uint32_t>(getpid()));
#else
    AddUInt32(mm, "pid", static_cast<uint32_t>(GetCurrentProcessId()));
#endif
    m->entries.push_back(mm);

    if (streamop_timer)
    {
        try
        {
            streamop_timer->cancel();
        }
        catch (std::exception&)
        {}
    }

    streamop_callback = callback;
    streamop_timer = RR_SHARED_PTR<boost::asio::deadline_timer>(
        new boost::asio::deadline_timer(_io_context, boost::posix_time::milliseconds(10000)));
    // Same as ASIOStreamBaseTransport::BeginStreamOp(): Shutdown() must take streamop_lock to cancel the timer, and
    // the bound shared_ptr keeps the lock alive for the shutdown listener
    RR_SHARED_PTR<ASIOStreamBaseTransport> t = RR_STATIC_POINTER_CAST<ASIOStreamBaseTransport>(shared_from_this());
    RobotRaconteurNode::asio_async_wait(
        node, streamop_timer, streamop_lock,
        boost::bind(&ASIOStreamBaseTransport::StreamOp_timercallback, t, boost::asio::placeholders::error));
    streamop_waiting = true;

    boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h =
        boost::bind(&ManagedTransportControl::SimpleAsyncEndSendMessage,
                    RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1));
    AsyncSendMessage(m, h);
}

RR_SHARED_PTR<RRObject> ManagedTransportControl::UnpackStreamOpResponse(const RR_INTRUSIVE_PTR<MessageEntry>& response,
                                                                        const RR_INTRUSIVE_PTR<MessageHeader>& header)
{
    if (response->MemberName != "ManagedConnect")
    {
        return ASIOStreamBaseTransport::UnpackStreamOpResponse(response, header);
    }

    if (response->Error != MessageErrorType_None)
    {
        RobotRaconteurExceptionUtil::ThrowMessageEntryException(response);
    }

    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    RR_SHARED_PTR<ManagedConnectResult> res = RR_MAKE_SHARED<ManagedConnectResult>();
    std::vector<uint32_t> caps = GetUInt32Array(response, "capabilities");
    res->version = GetCapabilityPage(caps, CAPABILITY_CONTROL_PAGE);
    res->member_capabilities = GetCapabilityPage(caps, CAPABILITY_MEMBER_PAGE);
    if (!IsSingleBit(res->version) || !(res->version & SUPPORTED_CONTROL_VERSIONS))
    {
        throw ProtocolException("ManagedTransport unsupported broker protocol version");
    }
    res->schemes = GetStringList(n.get(), response, "schemes");
    res->nodeid = GetString(response, "nodeid");
    res->nodename = GetString(response, "nodename");
    res->data_address = GetString(response, "data_address");
    res->listen_dir = GetString(response, "listen_dir");
    std::vector<std::string> flags = GetStringList(n.get(), response, "flags");
    res->flags.insert(flags.begin(), flags.end());
    res->session = GetString(response, "session");
    res->brokerid = header->SenderNodeID;

    {
        boost::unique_lock<boost::shared_mutex> lock(RemoteNodeID_lock);
        RemoteNodeID = header->SenderNodeID;
    }

    return res;
}

RR_INTRUSIVE_PTR<MessageEntry> ManagedTransportControl::ProcessStreamOpRequest(
    const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header)
{
    if (request->MemberName == "CreateConnection")
    {
        RR_INTRUSIVE_PTR<MessageEntry> mmret = CreateMessageEntry(MessageEntryType_StreamOpRet, request->MemberName);
        SetEntryError(mmret, MessageErrorType_ProtocolError, "RobotRaconteur.ProtocolError",
                      "Invalid Stream Operation");
        return mmret;
    }
    return ASIOStreamBaseTransport::ProcessStreamOpRequest(request, header);
}

void ManagedTransportControl::SendControlMessage(const RR_INTRUSIVE_PTR<MessageEntry>& entry)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->header = CreateMessageHeader();
    NodeID my_nodeid;
    if (n->TryGetNodeID(my_nodeid))
    {
        m->header->SenderNodeID = my_nodeid;
    }
    std::string my_nodename;
    if (n->TryGetNodeName(my_nodename))
    {
        m->header->SenderNodeName = my_nodename;
    }
    {
        boost::shared_lock<boost::shared_mutex> lock(RemoteNodeID_lock);
        m->header->ReceiverNodeID = RemoteNodeID;
    }
    m->entries.push_back(entry);

    boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h =
        boost::bind(&ManagedTransportControl::SendControlMessageDone,
                    RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1));
    AsyncSendMessage(m, h);
}

void ManagedTransportControl::SendControlMessageDone(const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    if (err)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport control send failed: " << err->what() << ", closing");
        Close();
    }
}

void ManagedTransportControl::AsyncRequest(
    const RR_INTRUSIVE_PTR<MessageEntry>& request, int32_t timeout_ms,
    const boost::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&)>&
        handler)
{
    uint32_t requestid = 0;
    {
        boost::mutex::scoped_lock lock(requests_lock);
        if (requests_closed || !handshake_complete)
        {
            throw ConnectionException("ManagedTransport broker connection closed");
        }
        next_requestid++;
        if (next_requestid == 0)
            next_requestid++;
        requestid = next_requestid;

        request->EntryType = MessageEntryType_FunctionCallReq;
        request->ServicePath = CONTROL_SERVICE_PATH;
        request->RequestID = requestid;

        OutstandingRequest t;
        t.handler = handler;
        t.timer = RR_SHARED_PTR<boost::asio::deadline_timer>(new boost::asio::deadline_timer(_io_context));
        t.timer->expires_from_now(boost::posix_time::milliseconds(timeout_ms));
        // The response and Close() cancel this timer under requests_lock on other threads, so Shutdown() must take
        // it too. The handler holds this object, which keeps requests_lock alive for the shutdown listener.
        RobotRaconteurNode::asio_async_wait(
            node, t.timer, requests_lock,
            boost::bind(&ManagedTransportControl::RequestTimeout,
                        RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), requestid,
                        boost::asio::placeholders::error));
        requests.insert(std::make_pair(requestid, t));
    }

    SendControlMessage(request);
}

void ManagedTransportControl::RequestTimeout(uint32_t requestid, const boost::system::error_code& ec)
{
    if (ec == boost::asio::error::operation_aborted)
        return;
    boost::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&)> h;
    {
        boost::mutex::scoped_lock lock(requests_lock);
        std::map<uint32_t, OutstandingRequest>::iterator e = requests.find(requestid);
        if (e == requests.end())
            return;
        h = e->second.handler;
        requests.erase(e);
    }
    detail::InvokeHandlerWithException<const RR_INTRUSIVE_PTR<MessageEntry>&>(
        node, h, RR_MAKE_SHARED<RequestTimeoutException>("ManagedTransport broker request timed out"));
}

void ManagedTransportControl::SendControlResponse(const RR_INTRUSIVE_PTR<MessageEntry>& response)
{
    SendControlMessage(response);
}

void ManagedTransportControl::MessageReceived(const RR_INTRUSIVE_PTR<Message>& m)
{
    if (m->entries.size() != 1)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport control message must have one entry, closing");
        Close();
        return;
    }

    RR_INTRUSIVE_PTR<MessageEntry> e = m->entries[0];
    if (e->ServicePath != CONTROL_SERVICE_PATH)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport ignoring control message for unknown path \""
                                               << e->ServicePath << "\"");
        return;
    }

    if (e->EntryType == MessageEntryType_FunctionCallRes)
    {
        boost::function<void(const RR_INTRUSIVE_PTR<MessageEntry>&, const RR_SHARED_PTR<RobotRaconteurException>&)> h;
        {
            boost::mutex::scoped_lock lock(requests_lock);
            std::map<uint32_t, OutstandingRequest>::iterator t = requests.find(e->RequestID);
            if (t != requests.end())
            {
                h = t->second.handler;
                if (t->second.timer)
                {
                    boost::system::error_code ec;
                    t->second.timer->cancel(ec);
                }
                requests.erase(t);
            }
        }

        if (!h)
        {
            // The request timed out
            RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
            if (i)
                i->LateResponse(RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), e);
            return;
        }

        if (e->Error != MessageErrorType_None)
        {
            detail::InvokeHandlerWithException<const RR_INTRUSIVE_PTR<MessageEntry>&>(
                node, h, RobotRaconteurExceptionUtil::MessageEntryToException(e));
        }
        else
        {
            detail::InvokeHandler(node, h, e);
        }
        return;
    }

    if (e->EntryType == MessageEntryType_FunctionCallReq)
    {
        RR_INTRUSIVE_PTR<MessageEntry> ret;
        RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
        try
        {
            if (!i)
                throw InvalidOperationException("Transport has been released");
            ret = i->HandleControlRequest(RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()), e);
        }
        catch (std::exception& exp)
        {
            ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                               "ManagedTransport control request \"" << e->MemberName
                                                                                     << "\" failed: " << exp.what());
            ret = CreateMessageEntry(MessageEntryType_FunctionCallRes, e->MemberName);
            RobotRaconteurExceptionUtil::ExceptionToMessageEntry(exp, ret);
        }

        if (ret)
        {
            ret->EntryType = MessageEntryType_FunctionCallRes;
            ret->ServicePath = CONTROL_SERVICE_PATH;
            ret->MemberName = e->MemberName;
            ret->RequestID = e->RequestID;
            SendControlMessage(ret);
        }
        return;
    }

    ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                       "ManagedTransport ignoring control message with entry type " << e->EntryType);
}

void ManagedTransportControl::Close()
{
    std::map<uint32_t, OutstandingRequest> t;
    {
        boost::mutex::scoped_lock lock(requests_lock);
        if (requests_closed)
            return;
        requests_closed = true;
        t.swap(requests);
        // Under requests_lock, which the node shutdown listener takes to cancel these timers
        for (std::map<uint32_t, OutstandingRequest>::iterator e = t.begin(); e != t.end(); ++e)
        {
            if (e->second.timer)
            {
                boost::system::error_code ec;
                e->second.timer->cancel(ec);
            }
        }
    }

    CloseSocket();

    try
    {
        ASIOStreamBaseTransport::Close();
    }
    catch (std::exception&)
    {}

    for (std::map<uint32_t, OutstandingRequest>::iterator e = t.begin(); e != t.end(); ++e)
    {
        detail::PostHandlerWithException<const RR_INTRUSIVE_PTR<MessageEntry>&>(
            node, e->second.handler, RR_MAKE_SHARED<ConnectionException>("ManagedTransport broker connection closed"),
            true, false);
    }

    RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
    if (i)
    {
        i->ControlClosed(RR_STATIC_POINTER_CAST<ManagedTransportControl>(shared_from_this()));
    }
}

uint32_t ManagedTransportControl::GetLocalEndpoint() { return 0; }

uint32_t ManagedTransportControl::GetRemoteEndpoint() { return 0; }

void ManagedTransportControl::CheckConnection(uint32_t endpoint)
{
    RR_UNUSED(endpoint);
    throw ConnectionException("Invalid endpoint for ManagedTransport control link");
}

RR_SHARED_PTR<Transport> ManagedTransportControl::GetTransport()
{
    RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
    if (!i)
        throw InvalidOperationException("Transport has been released");
    return i->GetParent();
}

// ---------------------------------------------------------------------------
// ManagedTransportConnection
// ---------------------------------------------------------------------------

ManagedTransportConnection::ManagedTransportConnection(const RR_SHARED_PTR<ManagedTransportImpl>& impl,
                                                       const RR_SHARED_PTR<RobotRaconteurNode>& node, bool server,
                                                       uint32_t local_endpoint, const ManagedConnectionInfo& info)
    : ManagedTransportStreamBase(node), closed(false)
{
    this->impl = impl;
    this->server = server;
    this->m_LocalEndpoint = local_endpoint;
    this->m_RemoteEndpoint = 0;
    this->info = info;

    // Like LocalTransport, the socket closes immediately if the peer or broker exits
    this->HeartbeatPeriod = 30000;
    this->ReceiveTimeout = 600000;
    this->max_message_size = 12 * 1024 * 1024;
}

void ManagedTransportConnection::AsyncAttachSocket(
    const RR_SHARED_PTR<ManagedSocket>& socket, const NodeID& target_nodeid, const std::string& target_nodename,
    const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& callback)
{
    {
        boost::recursive_mutex::scoped_lock lock(close_lock);
        if (closed)
        {
            // Closed by the transport before the attach started
            socket->Close();
            detail::PostHandlerWithException(
                node, callback, RR_MAKE_SHARED<ConnectionException>("ManagedTransport has been closed"), true, false);
            return;
        }
        boost::mutex::scoped_lock lock2(socket_lock);
        this->socket = socket;
    }
    ASIOStreamBaseTransport::AsyncAttachStream(server, target_nodeid, target_nodename, callback);
}

bool ManagedTransportConnection::CheckClientNodeID(const NodeID& id)
{
    return !server || info.attested_nodeid.IsAnyNode() || id == info.attested_nodeid;
}

RR_INTRUSIVE_PTR<MessageEntry> ManagedTransportConnection::ProcessStreamOpRequest(
    const RR_INTRUSIVE_PTR<MessageEntry>& request, const RR_INTRUSIVE_PTR<MessageHeader>& header)
{
    if (request->MemberName == "CreateConnection" && !CheckClientNodeID(header->SenderNodeID))
    {
        ROBOTRACONTEUR_LOG_WARNING_COMPONENT(node, Transport, m_LocalEndpoint,
                                             "ManagedTransport client NodeID " << header->SenderNodeID.ToString()
                                                                               << " does not match broker attestation "
                                                                               << info.attested_nodeid.ToString()
                                                                               << ", closing");
        Close();
        return RR_INTRUSIVE_PTR<MessageEntry>();
    }
    return ASIOStreamBaseTransport::ProcessStreamOpRequest(request, header);
}

void ManagedTransportConnection::MessageReceived(const RR_INTRUSIVE_PTR<Message>& m)
{
    RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
    if (!i)
        return;
    RR_SHARED_PTR<ManagedTransport> p = i->GetParent();
    if (!p)
        return;

    // The service takes the client's NodeID from the message header, so the header must carry the
    // attested one too. GetRemoteNodeID() is any until CreateConnection succeeds.
    if (!CheckClientNodeID(GetRemoteNodeID()) || !CheckClientNodeID(m->header->SenderNodeID))
    {
        ROBOTRACONTEUR_LOG_WARNING_COMPONENT(node, Transport, m_LocalEndpoint,
                                             "ManagedTransport message from a NodeID that does not match broker "
                                             "attestation "
                                                 << info.attested_nodeid.ToString() << ", closing");
        Close();
        return;
    }

    // A connection carries one client/service endpoint pair
    if (m->entries.size() == 1 && (m->entries[0]->EntryType == MessageEntryType_ConnectClient ||
                                   m->entries[0]->EntryType == MessageEntryType_ConnectClientCombined))
    {
        bool already_connected = false;
        {
            boost::shared_lock<boost::shared_mutex> lock(RemoteNodeID_lock);
            already_connected = (m_LocalEndpoint != 0);
        }
        if (already_connected)
        {
            ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, m_LocalEndpoint,
                                               "Connect request received on a connected transport, closing");
            Close();
            return;
        }
    }

    RR_INTRUSIVE_PTR<Message> ret = p->SpecialRequest(m, shared_from_this());
    if (ret != 0)
    {
        try
        {
            if ((m->entries.at(0)->EntryType == MessageEntryType_ConnectionTest ||
                 m->entries.at(0)->EntryType == MessageEntryType_ConnectionTestRet))
            {
                if (m->entries.at(0)->Error != MessageErrorType_None)
                {
                    Close();
                    return;
                }
            }

            if ((ret->entries.at(0)->EntryType == MessageEntryType_ConnectClientRet ||
                 ret->entries.at(0)->EntryType == MessageEntryType_ReconnectClient ||
                 ret->entries.at(0)->EntryType == MessageEntryType_ConnectClientCombinedRet) &&
                ret->entries.at(0)->Error == MessageErrorType_None)
            {
                if (ret->header->SenderNodeID == GetNode()->NodeID())
                {
                    {
                        boost::unique_lock<boost::shared_mutex> lock(RemoteNodeID_lock);
                        if (m_LocalEndpoint != 0)
                        {
                            throw InvalidOperationException("Already connected");
                        }

                        m_RemoteEndpoint = ret->header->ReceiverEndpoint;
                        m_LocalEndpoint = ret->header->SenderEndpoint;
                    }

                    i->register_transport(RR_STATIC_POINTER_CAST<ManagedTransportConnection>(shared_from_this()));
                    ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(
                        node, Transport, m_LocalEndpoint,
                        "ManagedTransport connection assigned LocalEndpoint: " << m_LocalEndpoint);
                }
            }

            boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h = boost::bind(
                &ManagedTransportConnection::SimpleAsyncEndSendMessage,
                RR_STATIC_POINTER_CAST<ManagedTransportConnection>(shared_from_this()), RR_BOOST_PLACEHOLDERS(_1));
            AsyncSendMessage(ret, h);
        }
        catch (std::exception& exp)
        {
            ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, m_LocalEndpoint,
                                               "SpecialRequest failed: " << exp.what());
            Close();
        }

        return;
    }

    try
    {
        std::string connecturl = i->GetConnectionURL(info.scheme);
        // NOLINTBEGIN(cppcoreguidelines-owning-memory)
        Transport::m_CurrentThreadTransportConnectionURL.reset(new std::string(RR_MOVE(connecturl)));
        Transport::m_CurrentThreadTransport.reset(new RR_SHARED_PTR<ITransportConnection>(
            RR_STATIC_POINTER_CAST<ManagedTransportConnection>(shared_from_this())));
        // NOLINTEND(cppcoreguidelines-owning-memory)
        p->MessageReceived(m);
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, m_LocalEndpoint,
                                           "ManagedTransport failed receiving message: " << exp.what());
        RobotRaconteurNode::TryHandleException(node, &exp);
        Close();
    }

    Transport::m_CurrentThreadTransportConnectionURL.reset(0);
    Transport::m_CurrentThreadTransport.reset(0);
}

void ManagedTransportConnection::Close()
{
    boost::recursive_mutex::scoped_lock lock(close_lock);
    if (!closed)
    {
        closed = true;

        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, m_LocalEndpoint, "ManagedTransport closing connection");
        CloseSocket();

        try
        {
            RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
            if (i)
            {
                i->erase_transport(RR_STATIC_POINTER_CAST<ManagedTransportConnection>(shared_from_this()));
                i->ReportClosed(info);
            }
        }
        catch (std::exception&)
        {}
    }

    // Every call: ASIOStreamBaseTransport::Close() does nothing until the stream is attached, and
    // an attach that raced a first Close() fails on the closed socket and calls Close() again
    ASIOStreamBaseTransport::Close();
}

uint32_t ManagedTransportConnection::GetLocalEndpoint() { return m_LocalEndpoint; }

uint32_t ManagedTransportConnection::GetRemoteEndpoint() { return m_RemoteEndpoint; }

void ManagedTransportConnection::CheckConnection(uint32_t endpoint)
{
    if (endpoint != m_LocalEndpoint || !connected.load())
    {
        throw ConnectionException("Connection lost");
    }
}

RR_SHARED_PTR<Transport> ManagedTransportConnection::GetTransport()
{
    RR_SHARED_PTR<ManagedTransportImpl> i = impl.lock();
    if (!i)
        throw InvalidOperationException("Transport has been released");
    RR_SHARED_PTR<ManagedTransport> p = i->GetParent();
    if (!p)
        throw InvalidOperationException("Transport has been released");
    return p;
}

bool ManagedTransportConnection::IsPeerVerified()
{
    if (!info.attested_verified || info.attested_nodeid.IsAnyNode())
        return false;
    return GetRemoteNodeID() == info.attested_nodeid;
}

std::map<std::string, std::string> ManagedTransportConnection::GetAttributes()
{
    std::map<std::string, std::string> o;
    o["mode"] = info.mode;
    o["scheme"] = info.scheme;
    o["connection_id"] = boost::lexical_cast<std::string>(info.broker_connection_id);
    o["verified"] = IsPeerVerified() ? "true" : "false";
    if (!info.attested_nodeid.IsAnyNode())
        o["peer_nodeid"] = info.attested_nodeid.ToString();
    if (!info.attested_nodename.empty())
        o["peer_nodename"] = info.attested_nodename;
    if (!info.attested_username.empty())
        o["peer_username"] = info.attested_username;
    for (std::map<std::string, std::string>::const_iterator e = info.attrs.begin(); e != info.attrs.end(); ++e)
    {
        o["attr." + e->first] = e->second;
    }
    return o;
}

// ---------------------------------------------------------------------------
// ManagedTransportImpl
// ---------------------------------------------------------------------------

std::list<RR_WEAK_PTR<ManagedTransportImpl> > ManagedTransportImpl::instances;
boost::mutex ManagedTransportImpl::instances_lock;

static bool ManagedTransport_parse_bool(const std::string& name, const std::string& v)
{
    std::string v1 = boost::to_lower_copy(boost::trim_copy(v));
    if (v1 == "true" || v1 == "1" || v1 == "yes")
        return true;
    if (v1 == "false" || v1 == "0" || v1 == "no")
        return false;
    throw InvalidArgumentException("Invalid boolean value for ManagedTransport option \"" + name + "\"");
}

static int32_t ManagedTransport_parse_int(const std::string& name, const std::string& v)
{
    try
    {
        int32_t i = boost::lexical_cast<int32_t>(boost::trim_copy(v));
        if (i < 0)
            throw InvalidArgumentException("");
        return i;
    }
    catch (std::exception&)
    {
        throw InvalidArgumentException("Invalid integer value for ManagedTransport option \"" + name + "\"");
    }
}

ManagedTransportImpl::ManagedTransportImpl(const RR_SHARED_PTR<RobotRaconteurNode>& node,
                                           const std::vector<std::string>& schemes,
                                           const std::map<std::string, std::string>& options)
{
    this->node = node;
    use_fd = false;
    fd = -1;
    fd_consumed = false;
    role_client = true;
    role_server = true;
    can_listen = true;
    reconnect_period = 5000;
    start_timeout = 10000;
    connect_in_background = false;
    closed = false;
    connecting = false;
    started = false;
    handshake_retries = 0;

    if (schemes.empty())
        throw InvalidArgumentException("ManagedTransport requires at least one scheme");
    BOOST_FOREACH (const std::string& s, schemes)
    {
        if (!IsValidScheme(s))
            throw InvalidArgumentException("Invalid ManagedTransport scheme \"" + s + "\"");
        if (IsReservedScheme(s))
            throw InvalidArgumentException("ManagedTransport scheme \"" + s + "\" is reserved");
        if (boost::range::find(requested_schemes, s) != requested_schemes.end())
            throw InvalidArgumentException("Duplicate ManagedTransport scheme \"" + s + "\"");
        requested_schemes.push_back(s);
    }

    for (std::map<std::string, std::string>::const_iterator e = options.begin(); e != options.end(); ++e)
    {
        if (e->first == "token")
        {
            token = e->second;
        }
        else if (e->first == "role")
        {
            std::vector<std::string> r;
            std::string v = boost::to_lower_copy(e->second);
            boost::split(r, v, boost::is_any_of(","));
            role_client = false;
            role_server = false;
            BOOST_FOREACH (std::string& r1, r)
            {
                boost::trim(r1);
                if (r1 == "client")
                    role_client = true;
                else if (r1 == "server")
                    role_server = true;
                else
                    throw InvalidArgumentException("Invalid ManagedTransport role \"" + r1 + "\"");
            }
            if (!role_client && !role_server)
                throw InvalidArgumentException("ManagedTransport role must include client or server");
        }
        else if (e->first == "nodename")
        {
            // The same rules as RobotRaconteurNode::SetNodeName()
            if (e->second.size() > 1024)
                throw InvalidArgumentException("NodeName too long");
            if (!boost::regex_match(e->second, boost::regex("^[a-zA-Z][a-zA-Z0-9_\\.\\-]*$")))
                throw InvalidArgumentException("\"" + e->second + "\" is an invalid NodeName");
            requested_nodename = e->second;
        }
        else if (e->first == "nodeid")
        {
            requested_nodeid = NodeID(e->second).ToString();
        }
        else if (e->first == "can_listen")
        {
            can_listen = ManagedTransport_parse_bool(e->first, e->second);
        }
        else if (e->first == "reconnect_period")
        {
            reconnect_period = ManagedTransport_parse_int(e->first, e->second);
        }
        else if (e->first == "start_timeout")
        {
            start_timeout = ManagedTransport_parse_int(e->first, e->second);
        }
        else if (e->first == "connect_in_background")
        {
            connect_in_background = ManagedTransport_parse_bool(e->first, e->second);
        }
        else
        {
            throw InvalidArgumentException("Unknown ManagedTransport option \"" + e->first + "\"");
        }
    }
    if (connect_in_background && reconnect_period <= 0)
        throw InvalidArgumentException("ManagedTransport option connect_in_background needs a reconnect_period");
}

void ManagedTransportImpl::Init(const RR_SHARED_PTR<ManagedTransport>& parent)
{
    boost::mutex::scoped_lock lock(this_lock);
    if (!this->parent.lock())
        this->parent = parent;
}

RR_SHARED_PTR<RobotRaconteurNode> ManagedTransportImpl::GetNode()
{
    RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
    if (!n)
        throw InvalidOperationException("Node has been released");
    return n;
}

RR_SHARED_PTR<ManagedTransport> ManagedTransportImpl::GetParent() { return parent.lock(); }

void ManagedTransportImpl::RegisterInstance(const RR_SHARED_PTR<ManagedTransportImpl>& impl)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = impl->node.lock();
    if (!n)
        throw InvalidOperationException("Node has been released");
    boost::mutex::scoped_lock lock(instances_lock);
    for (std::list<RR_WEAK_PTR<ManagedTransportImpl> >::iterator e = instances.begin(); e != instances.end();)
    {
        RR_SHARED_PTR<ManagedTransportImpl> other = e->lock();
        if (!other)
        {
            e = instances.erase(e);
            continue;
        }
        // Instances of other nodes in the process may use the same schemes
        if (other->node.lock() == n)
        {
            BOOST_FOREACH (const std::string& s, impl->requested_schemes)
            {
                if (boost::range::find(other->requested_schemes, s) != other->requested_schemes.end())
                {
                    throw InvalidArgumentException("ManagedTransport scheme \"" + s +
                                                   "\" is already used by another ManagedTransport on this node");
                }
            }
        }
        ++e;
    }
    instances.push_back(impl);
}

void ManagedTransportImpl::UnregisterInstance(const ManagedTransportImpl* impl)
{
    boost::mutex::scoped_lock lock(instances_lock);
    for (std::list<RR_WEAK_PTR<ManagedTransportImpl> >::iterator e = instances.begin(); e != instances.end();)
    {
        RR_SHARED_PTR<ManagedTransportImpl> other = e->lock();
        if (!other || other.get() == impl)
        {
            e = instances.erase(e);
            continue;
        }
        ++e;
    }
}

bool ManagedTransportImpl::IsClosed()
{
    boost::mutex::scoped_lock lock(this_lock);
    return closed;
}

void ManagedTransportImpl::AsyncStart(
    const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    boost::mutex::scoped_lock lock(this_lock);
    if (closed)
        throw InvalidOperationException("ManagedTransport has been closed");
    if (connect_in_background)
    {
        // The node is used before the broker answers, which would give it a default identity:
        // apply the requested one now
        RR_SHARED_PTR<RobotRaconteurNode> n = node.lock();
        if (!n)
            throw InvalidOperationException("Node has been released");
        NodeID id;
        if (!requested_nodeid.empty() && !n->TryGetNodeID(id))
            n->SetNodeID(NodeID(requested_nodeid));
        std::string name;
        if (!requested_nodename.empty() && !n->TryGetNodeName(name))
            n->SetNodeName(requested_nodename);
        // Done at once. A failed connect schedules a retry, because there is no start handler
        // waiting for it.
        detail::PostHandler(node, handler, false, false);
        started = true;
        bool retry_pending = reconnect_timer && reconnect_timer->expires_from_now() > boost::posix_time::seconds(0);
        if (connecting || control || retry_pending)
            return;
        connecting = true;
        lock.unlock();
        StartConnect();
        return;
    }
    if (control && control->IsHandshakeComplete())
    {
        detail::PostHandler(node, handler, false, false);
        return;
    }
    start_handlers.push_back(handler);
    if (connecting)
        return;
    connecting = true;
    started = true;
    lock.unlock();
    StartConnect();
}

void ManagedTransportImpl::StartConnect()
{
    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_SHARED_PTR<ManagedSocket> socket = RR_MAKE_SHARED<ManagedSocket>(n);
        {
            boost::mutex::scoped_lock lock(this_lock);
            if (closed)
                throw ConnectionException("ManagedTransport has been closed");
            if (use_fd)
            {
                if (fd_consumed)
                    throw ConnectionException("ManagedTransport inherited broker socket has been closed");
                fd_consumed = true;
            }
            // Close() closes it to abort the connect and the handshake
            connect_socket = socket;
        }
        if (use_fd)
        {
            socket->Assign(static_cast<int>(fd));
            if (!RobotRaconteurNode::TryPostToThreadPool(node, boost::bind(&ManagedTransportImpl::StartConnect2,
                                                                           shared_from_this(),
                                                                           boost::system::error_code(), socket)))
            {
                throw InvalidOperationException("Node has been released");
            }
            return;
        }

        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport connecting to broker \"" << broker_address << "\"");
        if (!socket->AsyncConnect(broker_address, boost::bind(&ManagedTransportImpl::StartConnect2, shared_from_this(),
                                                              boost::asio::placeholders::error, socket)))
        {
            throw InvalidOperationException("Node has been released");
        }
    }
    catch (std::exception& exp)
    {
        ConnectFailed(RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
    }
}

void ManagedTransportImpl::StartConnect2(const boost::system::error_code& ec,
                                         const RR_SHARED_PTR<ManagedSocket>& socket)
{
    if (ec)
    {
        ConnectFailed(RR_MAKE_SHARED<ConnectionException>("Could not connect to ManagedTransport broker \"" +
                                                          broker_address + "\": " + ec.message()));
        return;
    }

    if (IsClosed())
    {
        socket->Close();
        ConnectFailed(RR_MAKE_SHARED<ConnectionException>("ManagedTransport has been closed"));
        return;
    }

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_SHARED_PTR<ManagedTransportControl> c = RR_MAKE_SHARED<ManagedTransportControl>(shared_from_this(), n);

        RR_SHARED_PTR<ManagedConnectArgs> args = RR_MAKE_SHARED<ManagedConnectArgs>();
        args->schemes = requested_schemes;
        if (role_client && role_server)
            args->role = "client,server";
        else if (role_client)
            args->role = "client";
        else
            args->role = "server";
        args->token = token;
        NodeID id;
        if (n->TryGetNodeID(id))
            args->nodeid = id.ToString();
        else
            args->nodeid = requested_nodeid;
        std::string name;
        if (n->TryGetNodeName(name) && !name.empty())
            args->nodename = name;
        else
            args->nodename = requested_nodename;
        if (can_listen)
            args->member_capabilities |= CAPABILITY_MEMBER_CAN_LISTEN;

        boost::function<void(const RR_SHARED_PTR<ManagedConnectResult>&, const RR_SHARED_PTR<RobotRaconteurException>&)>
            h = boost::bind(&ManagedTransportImpl::StartConnect3, shared_from_this(), RR_BOOST_PLACEHOLDERS(_1),
                            RR_BOOST_PLACEHOLDERS(_2), c);
        c->AsyncStartControl(socket, args, h);
    }
    catch (std::exception& exp)
    {
        socket->Close();
        ConnectFailed(RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
    }
}

void ManagedTransportImpl::StartConnect3(const RR_SHARED_PTR<ManagedConnectResult>& res,
                                         const RR_SHARED_PTR<RobotRaconteurException>& err,
                                         const RR_SHARED_PTR<ManagedTransportControl>& c)
{
    if (err)
    {
        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, -1,
                                          "ManagedTransport broker handshake failed: " << err->what());
        // When the handshake is repeated, the broker may not have removed the first registration yet
        bool repeated = false;
        {
            boost::mutex::scoped_lock lock(this_lock);
            repeated = handshake_retries > 0;
        }
        bool in_use =
            err->Error == "RobotRaconteur.NodeIDAlreadyInUse" || err->Error == "RobotRaconteur.NodeNameAlreadyInUse";
        if (repeated && in_use && RetryHandshake(c))
        {
            return;
        }
        RobotRaconteurNode::TryPostToThreadPool(node, boost::bind(&ManagedTransportControl::Close, c));
        ConnectFailed(err);
        return;
    }

    bool resumed = false;
    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();

        // A broker-assigned identity applies only if the node has none yet
        bool identity_changed = false;
        if (!res->nodeid.empty())
        {
            NodeID assigned(res->nodeid);
            NodeID current;
            if (!n->TryGetNodeID(current))
            {
                try
                {
                    n->SetNodeID(assigned);
                }
                catch (InvalidOperationException&)
                {
                    // Set by another thread just now
                }
                n->TryGetNodeID(current);
            }
            identity_changed = current != assigned;
        }
        if (!res->nodename.empty() && !identity_changed)
        {
            std::string current;
            if (!n->TryGetNodeName(current))
            {
                try
                {
                    n->SetNodeName(res->nodename);
                }
                catch (InvalidOperationException&)
                {}
                n->TryGetNodeName(current);
            }
            if (current.empty())
            {
                // The name was set to empty and can't be changed. Repeating the handshake would not help
                ROBOTRACONTEUR_LOG_WARNING_COMPONENT(node, Transport, -1,
                                                     "ManagedTransport can't apply broker assigned NodeName \""
                                                         << res->nodename << "\", NodeName was already set to empty");
            }
            else
            {
                identity_changed = current != res->nodename;
            }
        }
        if (identity_changed)
        {
            // The node gained another identity during the handshake, for example from another broker
            ROBOTRACONTEUR_LOG_INFO_COMPONENT(
                node, Transport, -1,
                "ManagedTransport broker registered an identity that is not the node's, repeating the handshake");
            if (RetryHandshake(c))
                return;
            throw ConnectionException(
                "ManagedTransport broker registered this node with an identity that is not the node's");
        }

        BOOST_FOREACH (const std::string& s, res->schemes)
        {
            if (boost::range::find(requested_schemes, s) == requested_schemes.end())
            {
                throw ProtocolException("ManagedTransport broker accepted unrequested scheme \"" + s + "\"");
            }
        }

        resumed = BeginSession(n.get(), res->session);
    }
    catch (std::exception& exp)
    {
        RobotRaconteurNode::TryPostToThreadPool(node, boost::bind(&ManagedTransportControl::Close, c));
        ConnectFailed(RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
        return;
    }

    std::list<boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> > handlers;
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed)
        {
            lock.unlock();
            RobotRaconteurNode::TryPostToThreadPool(node, boost::bind(&ManagedTransportControl::Close, c));
            return;
        }
        control = c;
        connect_result = res;
        connecting = false;
        handshake_retries = 0;
        connect_socket.reset();
        handlers.swap(start_handlers);
    }

    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, -1,
                                      "ManagedTransport connected to broker "
                                          << res->brokerid.ToString() << " with schemes " << JoinSchemes(res->schemes));

    if (resumed)
    {
        SendConnectionsResumed(c);
    }

    // Gives the broker the current service nonce
    LocalNodeServicesChanged();

    BOOST_FOREACH (boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& h, handlers)
    {
        detail::PostHandler(node, h, false, false);
    }

    // The control link may have closed before it was installed
    if (!c->IsConnected())
    {
        ControlClosed(c);
    }
}

void ManagedTransportImpl::ConnectFailed(const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    std::list<boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> > handlers;
    bool reconnect = false;
    RR_SHARED_PTR<ManagedSocket> socket;
    {
        boost::mutex::scoped_lock lock(this_lock);
        connecting = false;
        handshake_retries = 0;
        socket.swap(connect_socket);
        handlers.swap(start_handlers);
        // Reconnect only after the first successful start, so Start() reports the failure. A Start() that
        // waited for a reconnect attempt also gets the failure, and must not end the reconnect attempts
        reconnect = (handlers.empty() || connect_result) && !closed && reconnect_period > 0 && !use_fd;
    }

    if (socket)
        socket->Close();

    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, -1, "ManagedTransport broker connect failed: " << err->what());

    BOOST_FOREACH (boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& h, handlers)
    {
        detail::PostHandlerWithException(node, h, err, false, false);
    }

    if (reconnect)
    {
        ScheduleReconnect();
    }
}

bool ManagedTransportImpl::RetryHandshake(const RR_SHARED_PTR<ManagedTransportControl>& c)
{
    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        boost::mutex::scoped_lock lock(this_lock);
        if (closed || use_fd || handshake_retries >= 6)
            return false;
        // connecting stays set, so start handlers keep waiting. Close() cancels the timer.
        // The delay lets the broker notice that the first control link has closed.
        int32_t delay = 25 << handshake_retries;
        reconnect_timer = RR_SHARED_PTR<boost::asio::deadline_timer>(
            new boost::asio::deadline_timer(n->GetThreadPool()->get_io_context()));
        reconnect_timer->expires_from_now(boost::posix_time::milliseconds(delay));
        if (!RobotRaconteurNode::asio_async_wait(node, reconnect_timer,
                                                 boost::bind(&ManagedTransportImpl::RetryHandshakeTimer,
                                                             shared_from_this(), boost::asio::placeholders::error)))
        {
            return false;
        }
        handshake_retries++;
        connect_socket.reset();
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not repeat the handshake: " << exp.what());
        return false;
    }
    RobotRaconteurNode::TryPostToThreadPool(node, boost::bind(&ManagedTransportControl::Close, c));
    return true;
}

void ManagedTransportImpl::RetryHandshakeTimer(const boost::system::error_code& ec)
{
    if (ec == boost::asio::error::operation_aborted)
        return;
    StartConnect();
}

void ManagedTransportImpl::ScheduleReconnect()
{
    try
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed || connecting)
            return;
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        reconnect_timer = RR_SHARED_PTR<boost::asio::deadline_timer>(
            new boost::asio::deadline_timer(n->GetThreadPool()->get_io_context()));
        reconnect_timer->expires_from_now(boost::posix_time::milliseconds(reconnect_period));
        RobotRaconteurNode::asio_async_wait(
            node, reconnect_timer,
            boost::bind(&ManagedTransportImpl::ReconnectTimer, shared_from_this(), boost::asio::placeholders::error));
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not schedule reconnect: " << exp.what());
    }
}

void ManagedTransportImpl::ReconnectTimer(const boost::system::error_code& ec)
{
    if (ec == boost::asio::error::operation_aborted)
        return;
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed || connecting || control)
            return;
        connecting = true;
    }
    ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1, "ManagedTransport reconnecting to broker");
    StartConnect();
}

void ManagedTransportImpl::ControlClosed(const RR_SHARED_PTR<ManagedTransportControl>& c)
{
    bool close_connections = false;
    bool reconnect = false;
    std::list<RR_SHARED_PTR<InboundState> > inbound;
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (!control || control != c)
            return;
        control.reset();
        if (connect_result)
        {
            close_connections = connect_result->flags.count("close_direct_on_broker_loss") != 0;
        }
        reconnect = !closed && reconnect_period > 0 && !use_fd;
    }

    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, -1, "ManagedTransport broker connection lost");

    {
        boost::mutex::scoped_lock lock(inbound_lock);
        inbound.swap(inbound_pending);
    }
    BOOST_FOREACH (RR_SHARED_PTR<InboundState>& s, inbound)
    {
        Inbound_Cleanup(s);
    }

    if (close_connections)
    {
        std::list<RR_SHARED_PTR<OutboundState> > outbound;
        {
            boost::mutex::scoped_lock lock(outbound_lock);
            outbound.swap(outbound_pending);
        }
        BOOST_FOREACH (RR_SHARED_PTR<OutboundState>& s, outbound)
        {
            Outbound_Fail(s, RR_MAKE_SHARED<ConnectionException>("ManagedTransport broker connection lost"), true);
        }
        CloseAllConnections(false);
    }

    if (reconnect)
    {
        ScheduleReconnect();
    }
}

void ManagedTransportImpl::Close()
{
    RR_SHARED_PTR<ManagedTransportControl> c;
    RR_SHARED_PTR<ManagedSocket> cs;
    std::list<boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> > handlers;
    std::list<RR_SHARED_PTR<InboundState> > inbound;
    std::list<RR_SHARED_PTR<OutboundState> > outbound;
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed)
            return;
        closed = true;
        c.swap(control);
        cs.swap(connect_socket);
        handlers.swap(start_handlers);
        if (reconnect_timer)
        {
            boost::system::error_code ec;
            reconnect_timer->cancel(ec);
            reconnect_timer.reset();
        }
    }

    UnregisterInstance(this);

    BOOST_FOREACH (boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& h, handlers)
    {
        try
        {
            detail::PostHandlerWithException(
                node, h, RR_MAKE_SHARED<ConnectionException>("ManagedTransport has been closed"), true, false);
        }
        catch (std::exception&)
        {}
    }

    {
        boost::mutex::scoped_lock lock(inbound_lock);
        inbound.swap(inbound_pending);
    }
    BOOST_FOREACH (RR_SHARED_PTR<InboundState>& s, inbound)
    {
        Inbound_Cleanup(s);
    }

    {
        boost::mutex::scoped_lock lock(outbound_lock);
        outbound.swap(outbound_pending);
    }
    BOOST_FOREACH (RR_SHARED_PTR<OutboundState>& s, outbound)
    {
        Outbound_Fail(s, RR_MAKE_SHARED<ConnectionException>("ManagedTransport has been closed"), true);
    }

    // Aborts a broker connect or handshake in progress
    if (cs)
        cs->Close();

    if (c)
    {
        try
        {
            c->Close();
        }
        catch (std::exception&)
        {}
    }

    CloseAllConnections(false);

    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, -1, "ManagedTransport closed");
}

bool ManagedTransportImpl::IsBrokerConnected()
{
    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
    return c && c->IsHandshakeComplete();
}

bool ManagedTransportImpl::IsExclusiveRequested()
{
    boost::mutex::scoped_lock lock(this_lock);
    return connect_result && connect_result->flags.count("exclusive") != 0;
}

std::vector<std::string> ManagedTransportImpl::GetSchemes()
{
    boost::mutex::scoped_lock lock(this_lock);
    if (connect_result)
        return connect_result->schemes;
    return requested_schemes;
}

std::string ManagedTransportImpl::SelectAcceptedScheme(const std::string& scheme)
{
    std::vector<std::string> accepted = GetSchemes();
    if (boost::range::find(accepted, scheme) != accepted.end())
        return scheme;
    return accepted.empty() ? requested_schemes.at(0) : accepted.front();
}

NodeID ManagedTransportImpl::GetBrokerNodeID()
{
    boost::mutex::scoped_lock lock(this_lock);
    if (!control || !connect_result)
        return NodeID::GetAny();
    return connect_result->brokerid;
}

std::string ManagedTransportImpl::GetBrokerServiceURL(const std::string& service)
{
    if (service.empty() || !boost::regex_match(service, boost::regex("^[A-Za-z0-9_\\.\\-]+$")))
        throw InvalidArgumentException("Invalid service name");
    NodeID broker_id;
    std::string scheme;
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (!control || !connect_result || connect_result->schemes.empty())
            throw InvalidOperationException("ManagedTransport is not connected to a broker");
        broker_id = connect_result->brokerid;
        scheme = connect_result->schemes.at(0);
    }
    if (broker_id.IsAnyNode())
        throw InvalidOperationException("ManagedTransport broker did not report a NodeID");
    return scheme + ":///?nodeid=" + broker_id.ToString("D") + "&service=" + service;
}

RR_SHARED_PTR<ManagedTransportControl> ManagedTransportImpl::GetControl()
{
    boost::mutex::scoped_lock lock(this_lock);
    return control;
}

std::string ManagedTransportImpl::GetConnectionURL(const std::string& scheme)
{
    if (!scheme.empty())
        return scheme + ":///";
    return requested_schemes.at(0) + ":///";
}

RR_INTRUSIVE_PTR<MessageEntry> ManagedTransportImpl::HandleControlRequest(
    const RR_SHARED_PTR<ManagedTransportControl>& c, const RR_INTRUSIVE_PTR<MessageEntry>& request)
{
    RR_UNUSED(c);
    const MessageStringPtr& op = request->MemberName;
    ROBOTRACONTEUR_LOG_TRACE_COMPONENT(node, Transport, -1, "ManagedTransport control request \"" << op << "\"");

    if (op == "IncomingTransportConnection")
    {
        return Inbound_Request(request);
    }
    if (op == "GetLocalNodeServices")
    {
        return GetLocalNodeServicesRequest(request);
    }
    if (op == "CloseConnections")
    {
        std::vector<uint64_t> ids = GetUInt64Array(request, "connection_ids");
        std::set<uint64_t> ids1(ids.begin(), ids.end());
        CloseConnectionsByBrokerId(GetSession(), ids1);
        return CreateMessageEntry(MessageEntryType_FunctionCallRes, op);
    }

    RR_INTRUSIVE_PTR<MessageEntry> ret = CreateMessageEntry(MessageEntryType_FunctionCallRes, op);
    SetEntryError(ret, MessageErrorType_MemberNotFound, "RobotRaconteur.MemberNotFound",
                  "Unknown ManagedNodeControl operation");
    return ret;
}

void ManagedTransportImpl::LateResponse(const RR_SHARED_PTR<ManagedTransportControl>& c,
                                        const RR_INTRUSIVE_PTR<MessageEntry>& response)
{
    if (response->MemberName != "RequestTransportConnection" || response->Error != MessageErrorType_None ||
        GetControl() != c)
        return;
    ManagedConnectionInfo info;
    try
    {
        info.mode = GetString(response, "mode");
        info.broker_connection_id = GetUInt64(response, "connection_id", 0);
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport invalid late connection response: " << exp.what());
        return;
    }
    info.session = GetSession();
    ReportClosed(info);
}

RR_INTRUSIVE_PTR<MessageEntry> ManagedTransportImpl::GetLocalNodeServicesRequest(
    const RR_INTRUSIVE_PTR<MessageEntry>& request)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    RR_INTRUSIVE_PTR<MessageEntry> ret = CreateMessageEntry(MessageEntryType_FunctionCallRes, request->MemberName);
    std::string scheme = SelectAcceptedScheme(GetString(request, "scheme"));

    RR_SHARED_PTR<ServiceIndexer> indexer = RR_MAKE_SHARED<ServiceIndexer>(n);
    RR_INTRUSIVE_PTR<RRMap<int32_t, RobotRaconteurServiceIndex::ServiceInfo> > services;
    // NOLINTBEGIN(cppcoreguidelines-owning-memory)
    Transport::m_CurrentThreadTransportConnectionURL.reset(new std::string(GetConnectionURL(scheme)));
    // NOLINTEND(cppcoreguidelines-owning-memory)
    try
    {
        services = indexer->GetLocalNodeServices();
    }
    catch (std::exception&)
    {
        Transport::m_CurrentThreadTransportConnectionURL.reset(0);
        throw;
    }
    Transport::m_CurrentThreadTransportConnectionURL.reset(0);

    ret->AddElement("services", n->PackMapType<int32_t, RobotRaconteurServiceIndex::ServiceInfo>(services));
    AddString(ret, "service_nonce", n->GetServiceStateNonce());
    return ret;
}

// Outbound connections

struct ManagedTransportImpl::OutboundState
{
    std::string url;
    ParseConnectionURLResult url_res;
    RR_SHARED_PTR<Endpoint> ep;
    boost::function<void(const RR_SHARED_PTR<ITransportConnection>&, const RR_SHARED_PTR<RobotRaconteurException>&)>
        handler;
    RR_SHARED_PTR<ManagedTransportControl> control;

    std::string mode;
    std::string address;
    std::vector<uint8_t> ticket;
    // Written with lock held. Revocation reads it from other threads
    ManagedConnectionInfo info;
    // info names a stream that is not reported to the broker by a ManagedTransportConnection
    bool report_closed;

    int32_t retry_delay;
    boost::posix_time::ptime retry_deadline;
    bool fallback_requested;
    bool done;
    // The data socket while it is dialed and the preface runs, guarded by lock
    RR_SHARED_PTR<ManagedSocket> socket;
    // The timer while a direct dial waits to retry, guarded by lock. Outbound_Fail cancels it.
    RR_SHARED_PTR<boost::asio::deadline_timer> retry_timer;
    boost::mutex lock;

    OutboundState() : report_closed(false), retry_delay(10), fallback_requested(false), done(false) {}
};

void ManagedTransportImpl::AsyncCreateTransportConnection(
    const std::string& url, const RR_SHARED_PTR<Endpoint>& e,
    const boost::function<void(const RR_SHARED_PTR<ITransportConnection>&,
                               const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    if (!role_client)
        throw ConnectionException("ManagedTransport is not configured as a client");

    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
    if (!c || !c->IsHandshakeComplete())
        throw ConnectionException("ManagedTransport broker not connected");

    RR_SHARED_PTR<OutboundState> state = RR_MAKE_SHARED<OutboundState>();
    state->url = url;
    state->url_res = ParseConnectionURL(url);
    if (!CanConnectService(url))
        throw ConnectionException("Invalid scheme for ManagedTransport");
    state->ep = e;
    state->handler = handler;
    state->control = c;
    {
        boost::mutex::scoped_lock lock(outbound_lock);
        outbound_pending.push_back(state);
    }
    try
    {
        // Close() swaps outbound_pending after setting closed, so a state added late fails here
        if (IsClosed())
            throw ConnectionException("ManagedTransport has been closed");

        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, e->GetLocalEndpoint(),
                                           "ManagedTransport requesting connection to " << url);

        RR_INTRUSIVE_PTR<MessageEntry> req =
            CreateMessageEntry(MessageEntryType_FunctionCallReq, "RequestTransportConnection");
        AddString(req, "url", url);
        c->AsyncRequest(req, 15000,
                        boost::bind(&ManagedTransportImpl::Outbound_RequestDone, shared_from_this(),
                                    RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), state));
    }
    catch (std::exception&)
    {
        bool reported = false;
        {
            boost::mutex::scoped_lock lock(state->lock);
            reported = state->done;
            state->done = true;
        }
        Outbound_Remove(state);
        // Close() may already have failed the state and called the handler
        if (reported)
            return;
        throw;
    }
}

void ManagedTransportImpl::Outbound_Remove(const RR_SHARED_PTR<OutboundState>& state)
{
    boost::mutex::scoped_lock lock(outbound_lock);
    outbound_pending.remove(state);
}

void ManagedTransportImpl::Outbound_Fail(const RR_SHARED_PTR<OutboundState>& state,
                                         const RR_SHARED_PTR<RobotRaconteurException>& err, bool post)
{
    RR_SHARED_PTR<ManagedSocket> socket;
    RR_SHARED_PTR<boost::asio::deadline_timer> retry_timer;
    bool report = false;
    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->done)
            return;
        state->done = true;
        socket.swap(state->socket);
        retry_timer.swap(state->retry_timer);
        std::swap(report, state->report_closed);
    }
    // The wait was started with the lock held, so it is no longer running concurrently here
    if (retry_timer)
    {
        boost::system::error_code ignored;
        retry_timer->cancel(ignored);
    }
    Outbound_Remove(state);
    if (report)
        ReportClosed(state->info);
    // Aborts a dial or preface in progress. A connection already attaching sees its socket close.
    if (socket)
        socket->Close();
    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, state->ep->GetLocalEndpoint(),
                                      "ManagedTransport failed to connect to " << state->url << ": " << err->what());
    if (post)
    {
        detail::PostHandlerWithException<const RR_SHARED_PTR<ITransportConnection>&>(node, state->handler, err, true,
                                                                                     false);
        return;
    }
    detail::InvokeHandlerWithException<const RR_SHARED_PTR<ITransportConnection>&>(node, state->handler, err);
}

void ManagedTransportImpl::Outbound_RequestDone(const RR_INTRUSIVE_PTR<MessageEntry>& ret,
                                                const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                const RR_SHARED_PTR<OutboundState>& state)
{
    if (err)
    {
        Outbound_Fail(state, err);
        return;
    }

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        state->mode = GetString(ret, "mode");
        state->address = GetString(ret, "address");
        std::string ticket_hex = GetString(ret, "ticket");
        if (state->mode != "direct" && state->mode != "relay")
            throw ProtocolException("ManagedTransport broker returned unknown connection mode \"" + state->mode + "\"");
        if (state->address.empty())
            throw ProtocolException("ManagedTransport broker returned empty connection address");
        if (!DecodeTicket(ticket_hex, state->ticket))
            throw ProtocolException("ManagedTransport broker returned invalid ticket");

        ManagedConnectionInfo info;
        info.mode = state->mode;
        info.scheme = state->url_res.scheme;
        info.session = GetSession();
        info.broker_connection_id = GetUInt64(ret, "connection_id", 0);
        info.attested_verified = GetUInt32(ret, "verified", 0) != 0;
        std::string peer_nodeid = GetString(ret, "peer_nodeid");
        if (!peer_nodeid.empty())
            info.attested_nodeid = NodeID(peer_nodeid);
        info.attested_nodename = GetString(ret, "peer_nodename");
        info.attested_username = GetString(ret, "peer_username");
        info.attrs = GetStringMap(n.get(), ret, "attrs");
        bool abandoned = false;
        {
            boost::mutex::scoped_lock lock(state->lock);
            abandoned = state->done;
            state->info = info;
            state->report_closed = !abandoned;
        }
        if (abandoned)
        {
            // Failed while the broker was answering, for example closed or revoked
            ReportClosed(info);
            return;
        }
        if (IsRevoked(info))
            throw ConnectionException("ManagedTransport connection was revoked by the broker");

        state->retry_delay = 10;
        state->retry_deadline = boost::posix_time::microsec_clock::universal_time() + boost::posix_time::seconds(2);
    }
    catch (std::exception& exp)
    {
        Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
        return;
    }

    ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, state->ep->GetLocalEndpoint(),
                                       "ManagedTransport broker selected " << state->mode << " mode, address \""
                                                                           << state->address << "\"");
    Outbound_Dial(state);
}

void ManagedTransportImpl::Outbound_Dial(const RR_SHARED_PTR<OutboundState>& state)
{
    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_SHARED_PTR<ManagedSocket> socket = RR_MAKE_SHARED<ManagedSocket>(n);
        {
            boost::mutex::scoped_lock lock(state->lock);
            // Failed or closed while a retry was waiting
            if (state->done)
                return;
            state->socket = socket;
        }
        if (!socket->AsyncConnect(state->address,
                                  boost::bind(&ManagedTransportImpl::Outbound_DialDone, shared_from_this(),
                                              boost::asio::placeholders::error, state, socket)))
        {
            throw InvalidOperationException("Node has been released");
        }
    }
    catch (std::exception& exp)
    {
        Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
    }
}

void ManagedTransportImpl::Outbound_DialDone(const boost::system::error_code& ec,
                                             const RR_SHARED_PTR<OutboundState>& state,
                                             const RR_SHARED_PTR<ManagedSocket>& socket)
{
    if (ec)
    {
        socket->Close();

        if (state->mode == "direct")
        {
            boost::posix_time::ptime now = boost::posix_time::microsec_clock::universal_time();
            if (IsRetryableConnectError(ec) &&
                now + boost::posix_time::milliseconds(state->retry_delay) < state->retry_deadline)
            {
                try
                {
                    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
                    RR_SHARED_PTR<boost::asio::deadline_timer> timer(
                        new boost::asio::deadline_timer(n->GetThreadPool()->get_io_context()));
                    timer->expires_from_now(boost::posix_time::milliseconds(state->retry_delay));
                    state->retry_delay *= 2;
                    boost::mutex::scoped_lock lock(state->lock);
                    // Failed or closed during the dial
                    if (state->done)
                        return;
                    if (!RobotRaconteurNode::asio_async_wait(
                            node, timer,
                            boost::bind(&ManagedTransportImpl::Outbound_RetryTimer, shared_from_this(),
                                        boost::asio::placeholders::error, state, timer)))
                    {
                        throw InvalidOperationException("Node has been released");
                    }
                    state->retry_timer = timer;
                    return;
                }
                catch (std::exception& exp)
                {
                    Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp));
                    return;
                }
            }

            if (!state->fallback_requested)
            {
                // The direct listener never appeared, or this process can't reach it. Ask once for a
                // relayed connection.
                state->fallback_requested = true;
                bool report = false;
                {
                    boost::mutex::scoped_lock lock(state->lock);
                    // Already failed, which aborted the dial
                    if (state->done)
                        return;
                    std::swap(report, state->report_closed);
                }
                if (report)
                    ReportClosed(state->info);
                ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, state->ep->GetLocalEndpoint(),
                                                   "ManagedTransport direct connection to \""
                                                       << state->address << "\" failed: " << ec.message()
                                                       << ", requesting relay mode fallback");
                try
                {
                    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
                    if (!c)
                        throw ConnectionException("ManagedTransport broker not connected");
                    RR_INTRUSIVE_PTR<MessageEntry> req =
                        CreateMessageEntry(MessageEntryType_FunctionCallReq, "RequestTransportConnection");
                    AddString(req, "url", state->url);
                    AddString(req, "prefer", "relay");
                    c->AsyncRequest(req, 15000,
                                    boost::bind(&ManagedTransportImpl::Outbound_RequestDone, shared_from_this(),
                                                RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), state));
                    return;
                }
                catch (std::exception& exp)
                {
                    Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(
                                             exp, MessageErrorType_ConnectionError));
                    return;
                }
            }
        }

        Outbound_Fail(state, RR_MAKE_SHARED<ConnectionException>("ManagedTransport could not connect to \"" +
                                                                 state->address + "\": " + ec.message()));
        return;
    }

    try
    {
        AsyncClientPreface(GetNode(), socket, state->ticket, 10000,
                           boost::bind(&ManagedTransportImpl::Outbound_PrefaceDone, shared_from_this(),
                                       RR_BOOST_PLACEHOLDERS(_1), state, socket));
    }
    catch (std::exception& exp)
    {
        Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
    }
}

void ManagedTransportImpl::Outbound_RetryTimer(const boost::system::error_code& ec,
                                               const RR_SHARED_PTR<OutboundState>& state,
                                               const RR_SHARED_PTR<boost::asio::deadline_timer>& timer)
{
    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->retry_timer == timer)
            state->retry_timer.reset();
    }
    if (ec)
    {
        // Also when Outbound_Fail cancelled the wait: then the state is already done
        Outbound_Fail(state, RR_MAKE_SHARED<OperationAbortedException>("ManagedTransport connect aborted"));
        return;
    }
    Outbound_Dial(state);
}

void ManagedTransportImpl::Outbound_PrefaceDone(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                const RR_SHARED_PTR<OutboundState>& state,
                                                const RR_SHARED_PTR<ManagedSocket>& socket)
{
    // Never retry after the preface has been sent
    if (err)
    {
        Outbound_Fail(state, err);
        return;
    }

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_SHARED_PTR<ManagedTransportConnection> conn = RR_MAKE_SHARED<ManagedTransportConnection>(
            shared_from_this(), n, false, state->ep->GetLocalEndpoint(), state->info);
        {
            boost::mutex::scoped_lock lock(state->lock);
            state->report_closed = false;
        }
        add_connection(conn);
        // Checked after add_connection: a Close() from here on finds the connection in
        // CloseAllConnections(), and one before it is seen here. The same goes for revocation.
        if (IsClosed())
        {
            conn->Close();
            throw ConnectionException("ManagedTransport has been closed");
        }
        if (IsRevoked(state->info))
        {
            conn->Close();
            throw ConnectionException("ManagedTransport connection was revoked by the broker");
        }
        boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h = boost::bind(
            &ManagedTransportImpl::Outbound_Attached, shared_from_this(), RR_BOOST_PLACEHOLDERS(_1), state, conn);
        conn->AsyncAttachSocket(socket, state->url_res.nodeid, state->url_res.nodename, h);
    }
    catch (std::exception& exp)
    {
        socket->Close();
        Outbound_Fail(state, RobotRaconteurExceptionUtil::ExceptionToSharedPtr(exp, MessageErrorType_ConnectionError));
    }
}

void ManagedTransportImpl::Outbound_Attached(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                             const RR_SHARED_PTR<OutboundState>& state,
                                             const RR_SHARED_PTR<ManagedTransportConnection>& conn)
{
    if (err)
    {
        conn->Close();
        Outbound_Fail(state, err);
        return;
    }

    if (!state->info.attested_nodeid.IsAnyNode() && conn->GetRemoteNodeID() != state->info.attested_nodeid)
    {
        conn->Close();
        Outbound_Fail(state, RR_MAKE_SHARED<ConnectionException>(
                                 "ManagedTransport peer NodeID does not match broker attestation"));
        return;
    }

    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->done)
        {
            lock.unlock();
            conn->Close();
            return;
        }
        state->done = true;
        state->socket.reset();
    }
    Outbound_Remove(state);

    register_transport(conn);
    ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, conn->GetLocalEndpoint(),
                                      "ManagedTransport connected to " << state->url << " in " << state->mode
                                                                       << " mode");
    detail::InvokeHandler(node, state->handler, RR_STATIC_POINTER_CAST<ITransportConnection>(conn));
}

// Inbound connections

struct ManagedTransportImpl::InboundState
{
    std::string mode;
    std::vector<uint8_t> ticket;
    ManagedConnectionInfo info;
    std::string listen_path;
    RR_SHARED_PTR<ManagedAcceptor> acceptor;
    RR_SHARED_PTR<ManagedSocket> socket;
    RR_SHARED_PTR<boost::asio::deadline_timer> timer;
    // Set by the accept handler. Until then asio may write to socket, so only the acceptor is closed.
    bool accepted;
    bool done;
    boost::mutex lock;

    InboundState() : accepted(false), done(false) {}

    // Close and unlink the one-shot listener. Call with lock held.
    void CloseListener()
    {
        if (acceptor)
        {
            acceptor->Close();
            acceptor.reset();
        }
        if (!listen_path.empty())
        {
#ifndef ROBOTRACONTEUR_WINDOWS
            unlink(listen_path.c_str());
#else
            DeleteFileA(listen_path.c_str());
#endif
            listen_path.clear();
        }
    }
};

RR_INTRUSIVE_PTR<MessageEntry> ManagedTransportImpl::Inbound_Request(const RR_INTRUSIVE_PTR<MessageEntry>& request)
{
    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    RR_INTRUSIVE_PTR<MessageEntry> ret = CreateMessageEntry(MessageEntryType_FunctionCallRes, request->MemberName);

    if (!role_server)
    {
        SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                      "ManagedTransport member is not configured as a server");
        return ret;
    }

    RR_SHARED_PTR<InboundState> state = RR_MAKE_SHARED<InboundState>();
    state->mode = GetString(request, "mode");
    if (!DecodeTicket(GetString(request, "ticket"), state->ticket))
        throw ProtocolException("ManagedTransport invalid ticket");

    std::string url = GetString(request, "url");
    ManagedConnectionInfo& info = state->info;
    info.mode = state->mode;
    std::string url_scheme;
    if (!url.empty())
    {
        try
        {
            url_scheme = ParseConnectionURL(url).scheme;
        }
        catch (std::exception&)
        {}
    }
    info.scheme = SelectAcceptedScheme(url_scheme);
    info.broker_connection_id = GetUInt64(request, "connection_id", 0);
    info.attested_verified = GetUInt32(request, "verified", 0) != 0;
    std::string peer_nodeid = GetString(request, "peer_nodeid");
    if (!peer_nodeid.empty())
        info.attested_nodeid = NodeID(peer_nodeid);
    info.attested_nodename = GetString(request, "peer_nodename");
    info.attested_username = GetString(request, "peer_username");
    info.attrs = GetStringMap(n.get(), request, "attrs");
    info.session = GetSession();
    if (IsRevoked(info))
    {
        SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                      "ManagedTransport connection was revoked by the broker");
        return ret;
    }

    std::string listen_dir = GetString(request, "listen_dir");
    std::string data_address = GetString(request, "address");
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (connect_result)
        {
            if (listen_dir.empty())
                listen_dir = connect_result->listen_dir;
            if (data_address.empty())
                data_address = connect_result->data_address;
        }
    }

    state->timer = RR_SHARED_PTR<boost::asio::deadline_timer>(
        new boost::asio::deadline_timer(n->GetThreadPool()->get_io_context()));
    state->timer->expires_from_now(boost::posix_time::seconds(10));

    if (state->mode == "direct")
    {
        if (!can_listen)
        {
            SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                          "ManagedTransport member cannot listen");
            return ret;
        }
        if (listen_dir.empty())
        {
            SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                          "ManagedTransport broker did not supply listen_dir");
            return ret;
        }

        std::string path;
        sockaddr_un empty_sockaddr = {};
        for (int tries = 0;; tries++)
        {
            path = listen_dir;
            if (!boost::ends_with(path, "/") && !boost::ends_with(path, "\\"))
                path += ROBOTRACONTEUR_PATHSEP;
            path += n->GetRandomString(16) + ".sock";
            if (path.size() > (sizeof(empty_sockaddr.sun_path) - 1))
                throw SystemResourceException("ManagedTransport listen path exceeds UNIX_PATH_MAX");

            try
            {
                RR_SHARED_PTR<ManagedAcceptor> acceptor = RR_MAKE_SHARED<ManagedAcceptor>(n);
                acceptor->Listen(path, 1);
                state->acceptor = acceptor;
                state->listen_path = path;
                break;
            }
            catch (std::exception&)
            {
                if (tries > 4)
                    throw;
            }
        }

        state->socket = RR_MAKE_SHARED<ManagedSocket>(n);
        Inbound_Start(state, "");

        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport listening for direct connection on \"" << path << "\"");
        AddString(ret, "address", path);
        return ret;
    }

    if (state->mode == "relay")
    {
        if (data_address.empty())
        {
            SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                          "ManagedTransport broker did not supply a data address");
            return ret;
        }

        state->socket = RR_MAKE_SHARED<ManagedSocket>(n);
        Inbound_Start(state, data_address);
        return ret;
    }

    SetEntryError(ret, MessageErrorType_ConnectionError, "RobotRaconteur.ConnectionError",
                  "ManagedTransport unsupported connection mode \"" + state->mode + "\"");
    return ret;
}

void ManagedTransportImpl::Inbound_Start(const RR_SHARED_PTR<InboundState>& state, const std::string& data_address)
{
    {
        boost::mutex::scoped_lock lock(inbound_lock);
        inbound_pending.push_back(state);
    }
    bool started = false;
    {
        boost::mutex::scoped_lock lock(state->lock);
        // Close() or a lost broker link may have cleaned the state up as soon as it was listed
        if (!state->done)
        {
            // Inbound_Cleanup() cancels the timer under state->lock, so node shutdown must take it too
            started = RobotRaconteurNode::asio_async_wait(node, state->timer, state->lock,
                                                          boost::bind(&ManagedTransportImpl::Inbound_Timeout,
                                                                      shared_from_this(),
                                                                      boost::asio::placeholders::error, state));
        }
        if (started)
        {
            if (state->mode == "direct")
            {
                started = state->acceptor->AsyncAccept(
                    state->socket, boost::bind(&ManagedTransportImpl::Inbound_Accepted, shared_from_this(),
                                               boost::asio::placeholders::error, state, state->socket));
            }
            else
            {
                started = state->socket->AsyncConnect(
                    data_address, boost::bind(&ManagedTransportImpl::Inbound_DialDone, shared_from_this(),
                                              boost::asio::placeholders::error, state, state->socket));
            }
        }
    }
    // Close() swaps inbound_pending after setting closed, so a state added late is cleaned up here.
    // Likewise one added after its id was revoked.
    if (!started || IsClosed() || IsRevoked(state->info))
    {
        Inbound_Cleanup(state);
        throw ConnectionException("ManagedTransport incoming connection cancelled");
    }
}

void ManagedTransportImpl::Inbound_Timeout(const boost::system::error_code& ec,
                                           const RR_SHARED_PTR<InboundState>& state)
{
    if (ec == boost::asio::error::operation_aborted)
        return;
    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->done)
            return;
    }
    ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1, "ManagedTransport incoming connection timed out");
    Inbound_Cleanup(state);
}

void ManagedTransportImpl::Inbound_Cleanup(const RR_SHARED_PTR<InboundState>& state)
{
    bool was_done = false;
    {
        boost::mutex::scoped_lock lock(state->lock);
        was_done = state->done;
        // A pending accept may still write to the socket: closing the listener aborts it, and the
        // accept handler closes the socket
        bool accept_pending = state->acceptor && !state->accepted;
        state->done = true;
        state->CloseListener();
        if (state->timer)
        {
            boost::system::error_code ec;
            state->timer->cancel(ec);
        }
        if (!was_done && state->socket && !accept_pending)
        {
            state->socket->Close();
        }
    }
    {
        boost::mutex::scoped_lock lock(inbound_lock);
        inbound_pending.remove(state);
    }
    if (!was_done)
        ReportClosed(state->info);
}

void ManagedTransportImpl::Inbound_Accepted(const boost::system::error_code& ec,
                                            const RR_SHARED_PTR<InboundState>& state,
                                            const RR_SHARED_PTR<ManagedSocket>& socket)
{
    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->done)
        {
            socket->Close();
            return;
        }
        // One-shot: the listener accepts exactly one connection
        state->accepted = true;
        state->CloseListener();
    }

    if (ec)
    {
        Inbound_Cleanup(state);
        return;
    }

    try
    {
        AsyncServerReadPreface(GetNode(), socket, 5000,
                               boost::bind(&ManagedTransportImpl::Inbound_PrefaceRead, shared_from_this(),
                                           RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2),
                                           RR_BOOST_PLACEHOLDERS(_3), state, socket));
    }
    catch (std::exception&)
    {
        Inbound_Cleanup(state);
    }
}

void ManagedTransportImpl::Inbound_PrefaceRead(const std::vector<uint8_t>& ticket, uint16_t status,
                                               const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<InboundState>& state,
                                               const RR_SHARED_PTR<ManagedSocket>& socket)
{
    if (err)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport incoming preface failed: " << err->what());
        Inbound_Cleanup(state);
        return;
    }

    bool ok = false;
    if (status == PrefaceStatus_OK)
    {
        if (ConstantTimeEqual(ticket, state->ticket))
        {
            ok = true;
        }
        else
        {
            status = PrefaceStatus_BadTicket;
            ROBOTRACONTEUR_LOG_WARNING_COMPONENT(node, Transport, -1,
                                                 "ManagedTransport incoming connection presented an invalid ticket");
        }
    }

    try
    {
        AsyncServerWritePrefaceReply(GetNode(), socket, status,
                                     boost::bind(&ManagedTransportImpl::Inbound_ReplyWritten, shared_from_this(),
                                                 RR_BOOST_PLACEHOLDERS(_1), state, socket, ok));
    }
    catch (std::exception&)
    {
        Inbound_Cleanup(state);
    }
}

void ManagedTransportImpl::Inbound_ReplyWritten(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                const RR_SHARED_PTR<InboundState>& state,
                                                const RR_SHARED_PTR<ManagedSocket>& socket, bool ok)
{
    if (err || !ok)
    {
        socket->Close();
        Inbound_Cleanup(state);
        return;
    }
    Inbound_Attach(state, socket);
}

void ManagedTransportImpl::Inbound_DialDone(const boost::system::error_code& ec,
                                            const RR_SHARED_PTR<InboundState>& state,
                                            const RR_SHARED_PTR<ManagedSocket>& socket)
{
    if (ec)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not dial broker data address: " << ec.message());
        Inbound_Cleanup(state);
        return;
    }

    try
    {
        AsyncClientPreface(GetNode(), socket, state->ticket, 5000,
                           boost::bind(&ManagedTransportImpl::Inbound_PrefaceDone, shared_from_this(),
                                       RR_BOOST_PLACEHOLDERS(_1), state, socket));
    }
    catch (std::exception&)
    {
        Inbound_Cleanup(state);
    }
}

void ManagedTransportImpl::Inbound_PrefaceDone(const RR_SHARED_PTR<RobotRaconteurException>& err,
                                               const RR_SHARED_PTR<InboundState>& state,
                                               const RR_SHARED_PTR<ManagedSocket>& socket)
{
    if (err)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport broker data preface failed: " << err->what());
        Inbound_Cleanup(state);
        return;
    }
    Inbound_Attach(state, socket);
}

static void ManagedTransport_inbound_attached(RR_WEAK_PTR<RobotRaconteurNode> node,
                                              const RR_SHARED_PTR<ManagedTransportConnection>& conn,
                                              const RR_SHARED_PTR<RobotRaconteurException>& err)
{
    if (err)
    {
        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, 0,
                                          "ManagedTransport incoming connection failed: " << err->what());
        conn->Close();
    }
}

void ManagedTransportImpl::Inbound_Attach(const RR_SHARED_PTR<InboundState>& state,
                                          const RR_SHARED_PTR<ManagedSocket>& socket)
{
    {
        boost::mutex::scoped_lock lock(state->lock);
        if (state->done)
        {
            socket->Close();
            return;
        }
        state->done = true;
        state->CloseListener();
        if (state->timer)
        {
            boost::system::error_code ec;
            state->timer->cancel(ec);
        }
    }

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_SHARED_PTR<ManagedTransportConnection> conn =
            RR_MAKE_SHARED<ManagedTransportConnection>(shared_from_this(), n, true, 0, state->info);
        add_connection(conn);
        {
            // Not before add_connection, so SendConnectionsResumed() always finds the stream
            boost::mutex::scoped_lock lock(inbound_lock);
            inbound_pending.remove(state);
        }
        // Checked after add_connection: a Close() from here on finds the connection in
        // CloseAllConnections(), and one before it is seen here. The same goes for revocation.
        if (IsClosed())
        {
            conn->Close();
            throw ConnectionException("ManagedTransport has been closed");
        }
        if (IsRevoked(state->info))
        {
            conn->Close();
            throw ConnectionException("ManagedTransport connection was revoked by the broker");
        }
        boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h =
            boost::bind(&ManagedTransport_inbound_attached, node, conn, RR_BOOST_PLACEHOLDERS(_1));
        conn->AsyncAttachSocket(socket, NodeID::GetAny(), "", h);
        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, 0,
                                          "ManagedTransport accepted " << state->mode << " mode connection");
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, 0,
                                          "ManagedTransport could not attach incoming connection: " << exp.what());
        socket->Close();
        {
            boost::mutex::scoped_lock lock(inbound_lock);
            inbound_pending.remove(state);
        }
    }
}

// Connection bookkeeping

void ManagedTransportImpl::register_transport(const RR_SHARED_PTR<ITransportConnection>& connection)
{
    boost::mutex::scoped_lock lock(TransportConnections_lock);
    TransportConnections.insert(std::make_pair(connection->GetLocalEndpoint(), connection));
}

void ManagedTransportImpl::erase_transport(const RR_SHARED_PTR<ITransportConnection>& connection)
{
    uint32_t endpoint = connection->GetLocalEndpoint();
    try
    {
        boost::mutex::scoped_lock lock(TransportConnections_lock);
        RR_UNORDERED_MAP<uint32_t, RR_SHARED_PTR<ITransportConnection> >::iterator e1 =
            TransportConnections.find(endpoint);
        if (e1 != TransportConnections.end() && e1->second == connection)
        {
            TransportConnections.erase(e1);
        }
    }
    catch (std::exception&)
    {}

    {
        boost::mutex::scoped_lock lock(connections_lock);
        for (std::list<RR_WEAK_PTR<ManagedTransportConnection> >::iterator e = all_connections.begin();
             e != all_connections.end();)
        {
            RR_SHARED_PTR<ManagedTransportConnection> c = e->lock();
            if (!c || c == connection)
            {
                e = all_connections.erase(e);
                continue;
            }
            ++e;
        }
    }

    if (endpoint != 0)
    {
        RR_SHARED_PTR<ManagedTransport> p = GetParent();
        if (p)
        {
            p->TransportConnectionClosed(endpoint);
        }
    }
}

void ManagedTransportImpl::add_connection(const RR_SHARED_PTR<ManagedTransportConnection>& connection)
{
    boost::mutex::scoped_lock lock(connections_lock);
    all_connections.push_back(connection);
}

RR_SHARED_PTR<ITransportConnection> ManagedTransportImpl::GetConnection(uint32_t endpoint)
{
    boost::mutex::scoped_lock lock(TransportConnections_lock);
    RR_UNORDERED_MAP<uint32_t, RR_SHARED_PTR<ITransportConnection> >::iterator e1 = TransportConnections.find(endpoint);
    if (e1 == TransportConnections.end())
    {
        throw ConnectionException("Transport connection to remote host not found");
    }
    return e1->second;
}

RR_SHARED_PTR<ManagedTransportConnection> ManagedTransportImpl::GetManagedConnection(uint32_t endpoint)
{
    return rr_cast<ManagedTransportConnection>(GetConnection(endpoint));
}

bool ManagedTransportImpl::BeginSession(RobotRaconteurNode* n, const std::string& session)
{
    // Without a session id every handshake starts a new one
    std::string s = session.empty() ? "local:" + ManagedTransportUtil::NewTicket(n) : session;
    boost::mutex::scoped_lock lock(session_lock);
    if (broker_session == s)
        return true;
    broker_session = s;
    revoked_ids.clear();
    revoked_order.clear();
    return false;
}

std::string ManagedTransportImpl::GetSession()
{
    boost::mutex::scoped_lock lock(session_lock);
    return broker_session;
}

bool ManagedTransportImpl::IsRevoked(const ManagedConnectionInfo& info)
{
    boost::mutex::scoped_lock lock(session_lock);
    return info.session == broker_session && revoked_ids.count(info.broker_connection_id) != 0;
}

void ManagedTransportImpl::ReportClosed(const ManagedConnectionInfo& info)
{
    if (info.mode != "direct")
        return;
    // Posted because the caller may hold connection locks
    RobotRaconteurNode::TryPostToThreadPool(
        node, boost::bind(&ManagedTransportImpl::ReportClosed2, shared_from_this(), info));
}

void ManagedTransportImpl::ReportClosed2(const ManagedConnectionInfo& info)
{
    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
    if (!c || !c->IsHandshakeComplete() || info.session != GetSession())
        return;
    try
    {
        RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "ConnectionsClosed");
        AddUInt64Array(req, "connection_ids", std::vector<uint64_t>(1, info.broker_connection_id));
        c->AsyncRequest(req, 10000, &ManagedTransport_ignore_response);
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not send ConnectionsClosed: " << exp.what());
    }
}

void ManagedTransportImpl::SendConnectionsResumed(const RR_SHARED_PTR<ManagedTransportControl>& c)
{
    std::string session = GetSession();
    std::set<uint64_t> ids;
    // Pending streams first: one that attaches meanwhile is in all_connections by the time it
    // leaves the pending lists
    {
        boost::mutex::scoped_lock lock(outbound_lock);
        BOOST_FOREACH (RR_SHARED_PTR<OutboundState>& s, outbound_pending)
        {
            boost::mutex::scoped_lock lock2(s->lock);
            if (s->info.mode == "direct" && s->info.session == session)
                ids.insert(s->info.broker_connection_id);
        }
    }
    {
        boost::mutex::scoped_lock lock(inbound_lock);
        BOOST_FOREACH (RR_SHARED_PTR<InboundState>& s, inbound_pending)
        {
            if (s->info.mode == "direct" && s->info.session == session)
                ids.insert(s->info.broker_connection_id);
        }
    }
    {
        boost::mutex::scoped_lock lock(connections_lock);
        BOOST_FOREACH (RR_WEAK_PTR<ManagedTransportConnection>& e, all_connections)
        {
            RR_SHARED_PTR<ManagedTransportConnection> s = e.lock();
            if (s && s->GetInfo().mode == "direct" && s->GetInfo().session == session)
                ids.insert(s->GetInfo().broker_connection_id);
        }
    }

    try
    {
        RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "ConnectionsResumed");
        AddUInt64Array(req, "connection_ids", std::vector<uint64_t>(ids.begin(), ids.end()));
        c->AsyncRequest(req, 10000,
                        boost::bind(&ManagedTransportImpl::ConnectionsResumedDone, shared_from_this(),
                                    RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), session));
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not send ConnectionsResumed: " << exp.what());
    }
}

void ManagedTransportImpl::ConnectionsResumedDone(const RR_INTRUSIVE_PTR<MessageEntry>& ret,
                                                  const RR_SHARED_PTR<RobotRaconteurException>& err,
                                                  const std::string& session)
{
    if (err)
    {
        // An older broker: keep the streams
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not resume connections: " << err->what());
        return;
    }
    std::vector<uint64_t> ids = GetUInt64Array(ret, "close_ids");
    CloseConnectionsByBrokerId(session, std::set<uint64_t>(ids.begin(), ids.end()));
}

void ManagedTransportImpl::CloseConnectionsByBrokerId(const std::string& session, const std::set<uint64_t>& ids)
{
    {
        boost::mutex::scoped_lock lock(session_lock);
        if (session != broker_session)
            return;
        BOOST_FOREACH (uint64_t id, ids)
        {
            if (revoked_ids.insert(id).second)
                revoked_order.push_back(id);
        }
        while (revoked_order.size() > MANAGED_TRANSPORT_MAX_REVOKED_IDS)
        {
            revoked_ids.erase(revoked_order.front());
            revoked_order.pop_front();
        }
    }

    // Streams still being set up
    std::vector<RR_SHARED_PTR<OutboundState> > outbound;
    {
        boost::mutex::scoped_lock lock(outbound_lock);
        BOOST_FOREACH (RR_SHARED_PTR<OutboundState>& s, outbound_pending)
        {
            boost::mutex::scoped_lock lock2(s->lock);
            if (s->info.session == session && ids.count(s->info.broker_connection_id) != 0)
                outbound.push_back(s);
        }
    }
    BOOST_FOREACH (RR_SHARED_PTR<OutboundState>& s, outbound)
    {
        Outbound_Fail(s, RR_MAKE_SHARED<ConnectionException>("ManagedTransport connection was revoked by the broker"),
                      true);
    }

    std::vector<RR_SHARED_PTR<InboundState> > inbound;
    {
        boost::mutex::scoped_lock lock(inbound_lock);
        BOOST_FOREACH (RR_SHARED_PTR<InboundState>& s, inbound_pending)
        {
            if (s->info.session == session && ids.count(s->info.broker_connection_id) != 0)
                inbound.push_back(s);
        }
    }
    BOOST_FOREACH (RR_SHARED_PTR<InboundState>& s, inbound)
    {
        Inbound_Cleanup(s);
    }

    std::vector<RR_SHARED_PTR<ManagedTransportConnection> > to_close;
    {
        boost::mutex::scoped_lock lock(connections_lock);
        BOOST_FOREACH (RR_WEAK_PTR<ManagedTransportConnection>& e, all_connections)
        {
            RR_SHARED_PTR<ManagedTransportConnection> c = e.lock();
            if (c && c->GetInfo().session == session && ids.count(c->GetInfo().broker_connection_id) != 0)
            {
                to_close.push_back(c);
            }
        }
    }
    BOOST_FOREACH (RR_SHARED_PTR<ManagedTransportConnection>& c, to_close)
    {
        ROBOTRACONTEUR_LOG_INFO_COMPONENT(node, Transport, c->GetLocalEndpoint(),
                                          "ManagedTransport broker revoked connection "
                                              << c->GetInfo().broker_connection_id);
        try
        {
            c->Close();
        }
        catch (std::exception&)
        {}
    }
}

void ManagedTransportImpl::CloseAllConnections(bool direct_only)
{
    std::vector<RR_SHARED_PTR<ManagedTransportConnection> > to_close;
    {
        boost::mutex::scoped_lock lock(connections_lock);
        BOOST_FOREACH (RR_WEAK_PTR<ManagedTransportConnection>& e, all_connections)
        {
            RR_SHARED_PTR<ManagedTransportConnection> c = e.lock();
            if (c && (!direct_only || c->GetInfo().mode == "direct"))
            {
                to_close.push_back(c);
            }
        }
    }
    BOOST_FOREACH (RR_SHARED_PTR<ManagedTransportConnection>& c, to_close)
    {
        try
        {
            c->Close();
        }
        catch (std::exception&)
        {}
    }
}

void ManagedTransportImpl::PeriodicCleanupTask()
{
    {
        boost::mutex::scoped_lock lock(TransportConnections_lock);
        for (RR_UNORDERED_MAP<uint32_t, RR_SHARED_PTR<ITransportConnection> >::iterator e =
                 TransportConnections.begin();
             e != TransportConnections.end();)
        {
            RR_SHARED_PTR<ManagedTransportConnection> e2 =
                RR_DYNAMIC_POINTER_CAST<ManagedTransportConnection>(e->second);
            if (!e2 || !e2->IsConnected())
            {
                e = TransportConnections.erase(e);
            }
            else
            {
                ++e;
            }
        }
    }
    {
        boost::mutex::scoped_lock lock(connections_lock);
        for (std::list<RR_WEAK_PTR<ManagedTransportConnection> >::iterator e = all_connections.begin();
             e != all_connections.end();)
        {
            RR_SHARED_PTR<ManagedTransportConnection> c = e->lock();
            if (!c || !c->IsConnected())
            {
                e = all_connections.erase(e);
                continue;
            }
            ++e;
        }
    }
}

// Discovery

bool ManagedTransportImpl::CanConnectService(boost::string_ref url)
{
    // A closed instance stays registered with the node, it must not claim URLs for a replacement
    if (!role_client || IsClosed())
        return false;
    BOOST_FOREACH (const std::string& s, requested_schemes)
    {
        if (boost::starts_with(url, s + "://"))
            return true;
    }
    return false;
}

std::vector<std::string> ManagedTransportImpl::GetServerListenUrls()
{
    std::vector<std::string> o;
    if (!role_server || !IsBrokerConnected())
        return o;
    RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
    NodeID id;
    if (!n->TryGetNodeID(id))
        return o;
    BOOST_FOREACH (const std::string& s, GetSchemes())
    {
        o.push_back(s + ":///?nodeid=" + id.ToString("D"));
    }
    return o;
}

static void ManagedTransport_empty_detected_nodes(
    RR_WEAK_PTR<RobotRaconteurNode> node,
    const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler)
{
    RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> > n = RR_MAKE_SHARED<std::vector<NodeDiscoveryInfo> >();
    detail::PostHandler(node, handler, n, true);
}

void ManagedTransportImpl::AsyncGetDetectedNodes(
    const std::vector<std::string>& schemes,
    const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler, int32_t timeout)
{
    std::vector<std::string> query_schemes;
    std::vector<std::string> my_schemes = GetSchemes();
    BOOST_FOREACH (const std::string& s, schemes)
    {
        if (boost::range::find(my_schemes, s) != my_schemes.end())
            query_schemes.push_back(s);
    }

    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
    if (query_schemes.empty() || !role_client || !c || !c->IsHandshakeComplete())
    {
        ManagedTransport_empty_detected_nodes(node, handler);
        return;
    }

    if (timeout < 0 || timeout > 5000)
        timeout = 5000;
    if (timeout < 100)
        timeout = 100;

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "QueryNodes");
        AddStringList(n.get(), req, "schemes", query_schemes);
        c->AsyncRequest(req, timeout,
                        boost::bind(&ManagedTransportImpl::QueryNodesDone, shared_from_this(),
                                    RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2), handler));
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1, "ManagedTransport QueryNodes failed: " << exp.what());
        ManagedTransport_empty_detected_nodes(node, handler);
    }
}

void ManagedTransportImpl::QueryNodesDone(
    const RR_INTRUSIVE_PTR<MessageEntry>& ret, const RR_SHARED_PTR<RobotRaconteurException>& err,
    const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler)
{
    RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> > o = RR_MAKE_SHARED<std::vector<NodeDiscoveryInfo> >();
    if (err)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1, "ManagedTransport QueryNodes failed: " << err->what());
        detail::InvokeHandler(node, handler, o);
        return;
    }

    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        std::vector<std::string> nodeids = GetStringList(n.get(), ret, "nodeids");
        std::vector<std::string> nodenames = GetStringList(n.get(), ret, "nodenames");
        std::vector<std::string> urls = GetStringList(n.get(), ret, "urls");
        std::vector<std::string> nonces = GetStringList(n.get(), ret, "service_nonces");
        if (nodenames.size() != nodeids.size() || urls.size() != nodeids.size() ||
            (!nonces.empty() && nonces.size() != nodeids.size()))
        {
            throw ProtocolException("ManagedTransport QueryNodes returned mismatched lists");
        }

        boost::posix_time::ptime now = n->NowNodeTime();
        std::vector<std::string> my_schemes = GetSchemes();
        for (size_t i = 0; i < nodeids.size(); i++)
        {
            NodeID id(nodeids[i]);
            // Only accept URLs for this instance's schemes
            bool scheme_ok = false;
            BOOST_FOREACH (const std::string& s, my_schemes)
            {
                if (boost::starts_with(urls[i], s + "://"))
                    scheme_ok = true;
            }
            if (!scheme_ok)
                continue;

            // The broker returns node addresses. Discovery expects the service index URL.
            NodeDiscoveryInfoURL u;
            u.URL = urls[i];
            if (u.URL.find("service=") == std::string::npos)
            {
                u.URL += (u.URL.find('?') == std::string::npos) ? "?" : "&";
                u.URL += "service=RobotRaconteurServiceIndex";
            }
            u.LastAnnounceTime = now;

            bool found = false;
            BOOST_FOREACH (NodeDiscoveryInfo& e, *o)
            {
                if (e.NodeID == id)
                {
                    e.URLs.push_back(u);
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                NodeDiscoveryInfo info;
                info.NodeID = id;
                info.NodeName = nodenames[i];
                info.URLs.push_back(u);
                if (!nonces.empty())
                    info.ServiceStateNonce = nonces[i];
                o->push_back(info);
            }
        }
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport invalid QueryNodes response: " << exp.what());
        o->clear();
    }

    detail::InvokeHandler(node, handler, o);
}

void ManagedTransportImpl::LocalNodeServicesChanged()
{
    if (!role_server)
        return;
    RR_SHARED_PTR<ManagedTransportControl> c = GetControl();
    if (!c || !c->IsHandshakeComplete())
        return;
    try
    {
        RR_SHARED_PTR<RobotRaconteurNode> n = GetNode();
        RR_INTRUSIVE_PTR<MessageEntry> req = CreateMessageEntry(MessageEntryType_FunctionCallReq, "ServicesChanged");
        AddString(req, "service_nonce", n->GetServiceStateNonce());
        c->AsyncRequest(req, 10000, &ManagedTransport_ignore_response);
    }
    catch (std::exception& exp)
    {
        ROBOTRACONTEUR_LOG_DEBUG_COMPONENT(node, Transport, -1,
                                           "ManagedTransport could not send ServicesChanged: " << exp.what());
    }
}

} // namespace detail

// ---------------------------------------------------------------------------
// ManagedTransport
// ---------------------------------------------------------------------------

ManagedTransport::ManagedTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node, const std::string& broker_address,
                                   const std::vector<std::string>& schemes,
                                   const std::map<std::string, std::string>& options)
    : Transport(node)
{
    if (!node)
        throw InvalidArgumentException("Node cannot be null");
    if (broker_address.empty())
        throw InvalidArgumentException("ManagedTransport broker address cannot be empty");
    impl = RR_MAKE_SHARED<detail::ManagedTransportImpl>(node, schemes, options);
    impl->broker_address = broker_address;
    detail::ManagedTransportImpl::RegisterInstance(impl);
    ROBOTRACONTEUR_LOG_TRACE_COMPONENT(node, Transport, -1, "ManagedTransport created");
}

ManagedTransport::ManagedTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node, int64_t fd,
                                   const std::vector<std::string>& schemes,
                                   const std::map<std::string, std::string>& options)
    : Transport(node)
{
    if (!node)
        throw InvalidArgumentException("Node cannot be null");
#ifdef ROBOTRACONTEUR_WINDOWS
    RR_UNUSED(fd);
    RR_UNUSED(schemes);
    RR_UNUSED(options);
    throw NotImplementedException("ManagedTransport inherited sockets are not supported on Windows");
#else
    if (fd < 0)
        throw InvalidArgumentException("Invalid ManagedTransport socket descriptor");
    // Child processes of this one must not share the control link
    int fd_flags = ::fcntl(static_cast<int>(fd), F_GETFD);
    if (fd_flags < 0 || ::fcntl(static_cast<int>(fd), F_SETFD, fd_flags | FD_CLOEXEC) < 0)
        throw InvalidArgumentException("Invalid ManagedTransport socket descriptor");
    impl = RR_MAKE_SHARED<detail::ManagedTransportImpl>(node, schemes, options);
    if (impl->connect_in_background)
        throw InvalidArgumentException("ManagedTransport option connect_in_background needs a broker socket path");
    impl->use_fd = true;
    impl->fd = fd;
    impl->broker_address = "fd:" + boost::lexical_cast<std::string>(fd);
    detail::ManagedTransportImpl::RegisterInstance(impl);
    ROBOTRACONTEUR_LOG_TRACE_COMPONENT(node, Transport, -1, "ManagedTransport created from inherited socket");
#endif
}

ManagedTransport::~ManagedTransport()
{
    if (impl)
    {
        try
        {
            impl->Close();
        }
        catch (...)
        {}
#ifndef ROBOTRACONTEUR_WINDOWS
        // Close an inherited descriptor that was never handed to a socket
        if (impl->use_fd && !impl->fd_consumed)
        {
            ::close(static_cast<int>(impl->fd));
        }
#endif
    }
}

void ManagedTransport::Start()
{
    ROBOTRACONTEUR_ASSERT_MULTITHREADED(node);

    if (TransportID == 0)
    {
        ROBOTRACONTEUR_LOG_WARNING_COMPONENT(
            node, Transport, -1,
            "ManagedTransport started before the transport was registered with the node. Call "
            "RobotRaconteurNode::RegisterTransport() before Start()");
    }

    RR_SHARED_PTR<detail::sync_async_handler<void> > d = RR_MAKE_SHARED<detail::sync_async_handler<void> >(
        RR_MAKE_SHARED<ConnectionException>("ManagedTransport broker handshake timed out"));
    boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)> h =
        boost::bind(&detail::sync_async_handler<void>::operator(), d, RR_BOOST_PLACEHOLDERS(_1));
    AsyncStart(h);
    // The event auto-resets: check the result directly instead of calling end_void(), which would wait again
    if (!d->ev->WaitOne(impl->start_timeout))
    {
        throw ConnectionException("ManagedTransport broker handshake timed out");
    }
    RR_SHARED_PTR<RobotRaconteurException> err;
    {
        boost::mutex::scoped_lock lock(d->data_lock);
        err = d->err;
    }
    if (err)
    {
        RobotRaconteurExceptionUtil::DownCastAndThrowException(err);
    }
}

void ManagedTransport::AsyncStart(const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    impl->Init(shared_from_this());
    impl->AsyncStart(handler);
}

bool ManagedTransport::IsBrokerConnected() { return impl->IsBrokerConnected(); }

bool ManagedTransport::IsExclusiveRequested() { return impl->IsExclusiveRequested(); }

std::vector<std::string> ManagedTransport::GetSchemes() { return impl->GetSchemes(); }

NodeID ManagedTransport::GetBrokerNodeID() { return impl->GetBrokerNodeID(); }

std::string ManagedTransport::GetBrokerServiceURL(const std::string& service)
{
    return impl->GetBrokerServiceURL(service);
}

static uint32_t ManagedTransport_obj_endpoint(const RR_SHARED_PTR<RRObject>& obj)
{
    RR_SHARED_PTR<ServiceStub> stub = RR_DYNAMIC_POINTER_CAST<ServiceStub>(obj);
    if (!stub)
        throw InvalidArgumentException("Object is not a connection");
    return stub->GetContext()->GetLocalEndpoint();
}

std::map<std::string, std::string> ManagedTransport::GetConnectionAttributes(uint32_t endpoint)
{
    return impl->GetManagedConnection(endpoint)->GetAttributes();
}

std::map<std::string, std::string> ManagedTransport::GetConnectionAttributes(const RR_SHARED_PTR<Endpoint>& endpoint)
{
    if (!endpoint)
        throw InvalidArgumentException("Endpoint cannot be null");
    return GetConnectionAttributes(endpoint->GetLocalEndpoint());
}

std::map<std::string, std::string> ManagedTransport::GetConnectionAttributes(const RR_SHARED_PTR<RRObject>& obj)
{
    return GetConnectionAttributes(ManagedTransport_obj_endpoint(obj));
}

std::map<std::string, std::string> ManagedTransport::GetConnectionAttributes(
    const RR_SHARED_PTR<ITransportConnection>& transport)
{
    RR_SHARED_PTR<detail::ManagedTransportConnection> c =
        RR_DYNAMIC_POINTER_CAST<detail::ManagedTransportConnection>(transport);
    if (!c)
        throw InvalidArgumentException("Not a ManagedTransport connection");
    return c->GetAttributes();
}

bool ManagedTransport::IsSecurePeerIdentityVerified(uint32_t endpoint)
{
    return impl->GetManagedConnection(endpoint)->IsPeerVerified();
}

bool ManagedTransport::IsSecurePeerIdentityVerified(const RR_SHARED_PTR<Endpoint>& endpoint)
{
    if (!endpoint)
        return false;
    return IsSecurePeerIdentityVerified(endpoint->GetLocalEndpoint());
}

bool ManagedTransport::IsSecurePeerIdentityVerified(const RR_SHARED_PTR<RRObject>& obj)
{
    return IsSecurePeerIdentityVerified(ManagedTransport_obj_endpoint(obj));
}

bool ManagedTransport::IsSecurePeerIdentityVerified(const RR_SHARED_PTR<ITransportConnection>& transport)
{
    RR_SHARED_PTR<detail::ManagedTransportConnection> c =
        RR_DYNAMIC_POINTER_CAST<detail::ManagedTransportConnection>(transport);
    if (!c)
        return false;
    return c->IsPeerVerified();
}

static std::string ManagedTransport_secure_identity(const RR_SHARED_PTR<detail::ManagedTransportConnection>& c)
{
    if (!c || !c->IsPeerVerified())
        throw AuthenticationException("Peer identity is not verified");
    return c->GetRemoteNodeID().ToString();
}

std::string ManagedTransport::GetSecurePeerIdentity(uint32_t endpoint)
{
    return ManagedTransport_secure_identity(impl->GetManagedConnection(endpoint));
}

std::string ManagedTransport::GetSecurePeerIdentity(const RR_SHARED_PTR<Endpoint>& endpoint)
{
    if (!endpoint)
        throw InvalidArgumentException("Endpoint cannot be null");
    return GetSecurePeerIdentity(endpoint->GetLocalEndpoint());
}

std::string ManagedTransport::GetSecurePeerIdentity(const RR_SHARED_PTR<RRObject>& obj)
{
    return GetSecurePeerIdentity(ManagedTransport_obj_endpoint(obj));
}

std::string ManagedTransport::GetSecurePeerIdentity(const RR_SHARED_PTR<ITransportConnection>& transport)
{
    return ManagedTransport_secure_identity(RR_DYNAMIC_POINTER_CAST<detail::ManagedTransportConnection>(transport));
}

// An entry for an error message, without its token: the message can end up in a log
static std::string ManagedTransport_redact_entry(const std::string& entry)
{
    size_t hash = entry.rfind('#');
    if (hash == std::string::npos)
        return entry;
    return entry.substr(0, hash) + "#<token>";
}

std::vector<std::map<std::string, std::string> > ManagedTransport::ParseBrokersEnvironment(const std::string& value)
{
    std::vector<std::map<std::string, std::string> > o;
    std::set<std::string> all_schemes;
    std::vector<std::string> entries;
    boost::split(entries, value, boost::is_any_of(";"));
    BOOST_FOREACH (std::string& e, entries)
    {
        boost::trim(e);
        if (e.empty())
            continue;
        size_t at = e.find('@');
        if (at == std::string::npos || at == 0 || at == e.size() - 1)
            throw InvalidArgumentException("Invalid ROBOTRACONTEUR_MANAGED_BROKERS entry \"" +
                                           ManagedTransport_redact_entry(e) + "\"");
        std::string schemes = e.substr(0, at);
        std::string target = e.substr(at + 1);
        std::map<std::string, std::string> m;
        size_t hash = target.rfind('#');
        if (hash != std::string::npos)
        {
            m["token"] = target.substr(hash + 1);
            target = target.substr(0, hash);
        }
        if (target.empty())
            throw InvalidArgumentException("Invalid ROBOTRACONTEUR_MANAGED_BROKERS entry \"" +
                                           ManagedTransport_redact_entry(e) + "\"");

        std::vector<std::string> s1;
        boost::split(s1, schemes, boost::is_any_of(","));
        std::vector<std::string> s2;
        BOOST_FOREACH (std::string& s, s1)
        {
            boost::trim(s);
            if (!detail::ManagedTransportUtil::IsValidScheme(s))
                throw InvalidArgumentException("Invalid scheme \"" + s + "\" in ROBOTRACONTEUR_MANAGED_BROKERS");
            if (!all_schemes.insert(s).second)
                throw InvalidArgumentException("Scheme \"" + s +
                                               "\" appears more than once in ROBOTRACONTEUR_MANAGED_BROKERS");
            s2.push_back(s);
        }
        m["schemes"] = boost::join(s2, ",");

        if (boost::starts_with(target, "fd:"))
        {
            std::string fd_str = target.substr(3);
            try
            {
                int64_t fd = boost::lexical_cast<int64_t>(fd_str);
                if (fd < 0)
                    throw InvalidArgumentException("");
            }
            catch (std::exception&)
            {
                throw InvalidArgumentException("Invalid fd in ROBOTRACONTEUR_MANAGED_BROKERS entry \"" +
                                               ManagedTransport_redact_entry(e) + "\"");
            }
            m["fd"] = fd_str;
        }
        else
        {
            m["address"] = target;
        }
        o.push_back(m);
    }
    return o;
}

std::vector<RR_SHARED_PTR<ManagedTransport> > ManagedTransport::CreateFromEnvironment(
    const RR_SHARED_PTR<RobotRaconteurNode>& node)
{
    std::vector<RR_SHARED_PTR<ManagedTransport> > o;
    const char* env = std::getenv("ROBOTRACONTEUR_MANAGED_BROKERS");
    if (!env)
        return o;

    typedef std::map<std::string, std::string> entry_type;
    std::vector<entry_type> entries = ParseBrokersEnvironment(env);
    try
    {
        BOOST_FOREACH (entry_type& e, entries)
        {
            std::vector<std::string> schemes;
            boost::split(schemes, e.at("schemes"), boost::is_any_of(","));
            std::map<std::string, std::string> options;
            if (e.count("token"))
                options["token"] = e.at("token");

            RR_SHARED_PTR<ManagedTransport> t;
            if (e.count("fd"))
            {
                t = RR_MAKE_SHARED<ManagedTransport>(node, boost::lexical_cast<int64_t>(e.at("fd")), schemes, options);
            }
            else
            {
                t = RR_MAKE_SHARED<ManagedTransport>(node, e.at("address"), schemes, options);
            }
            node->RegisterTransport(t);
            o.push_back(t);
            t->Start();
        }
    }
    catch (std::exception&)
    {
        BOOST_FOREACH (RR_SHARED_PTR<ManagedTransport>& t, o)
        {
            try
            {
                t->Close();
            }
            catch (std::exception&)
            {}
        }
        throw;
    }
    return o;
}

bool ManagedTransport::IsServer() const { return impl->role_server; }

bool ManagedTransport::IsClient() const { return impl->role_client; }

std::string ManagedTransport::GetUrlSchemeString() const { return impl->requested_schemes.at(0); }

std::vector<std::string> ManagedTransport::GetServerListenUrls() { return impl->GetServerListenUrls(); }

bool ManagedTransport::CanConnectService(boost::string_ref url) { return impl->CanConnectService(url); }

RR_SHARED_PTR<ITransportConnection> ManagedTransport::CreateTransportConnection(boost::string_ref url,
                                                                                const RR_SHARED_PTR<Endpoint>& e)
{
    ROBOTRACONTEUR_ASSERT_MULTITHREADED(node);

    RR_SHARED_PTR<detail::sync_async_handler<ITransportConnection> > d =
        RR_MAKE_SHARED<detail::sync_async_handler<ITransportConnection> >(
            RR_MAKE_SHARED<ConnectionException>("Timeout exception"));

    boost::function<void(const RR_SHARED_PTR<ITransportConnection>&, const RR_SHARED_PTR<RobotRaconteurException>&)> h =
        boost::bind(&detail::sync_async_handler<ITransportConnection>::operator(), d, RR_BOOST_PLACEHOLDERS(_1),
                    RR_BOOST_PLACEHOLDERS(_2));
    AsyncCreateTransportConnection(url, e, h);

    return d->end();
}

void ManagedTransport::AsyncCreateTransportConnection(
    boost::string_ref url, const RR_SHARED_PTR<Endpoint>& e,
    boost::function<void(const RR_SHARED_PTR<ITransportConnection>&, const RR_SHARED_PTR<RobotRaconteurException>&)>&
        handler)
{
    impl->Init(shared_from_this());
    impl->AsyncCreateTransportConnection(url.to_string(), e, handler);
}

static void ManagedTransport_close_timed(const boost::system::error_code& err,
                                         const RR_SHARED_PTR<detail::ManagedTransportImpl>& impl, uint32_t endpoint,
                                         const RR_SHARED_PTR<void>& timer)
{
    RR_UNUSED(timer);
    if (err)
        return;
    RR_SHARED_PTR<ITransportConnection> t;
    try
    {
        t = impl->GetConnection(endpoint);
    }
    catch (std::exception&)
    {
        return;
    }
    try
    {
        t->Close();
    }
    catch (std::exception&)
    {}
}

void ManagedTransport::CloseTransportConnection(const RR_SHARED_PTR<Endpoint>& e)
{
    RR_SHARED_PTR<ServerEndpoint> e2 = RR_DYNAMIC_POINTER_CAST<ServerEndpoint>(e);
    if (e2)
    {
        // Let the disconnect response reach the client first
        RR_SHARED_PTR<boost::asio::deadline_timer> timer(
            new boost::asio::deadline_timer(GetNode()->GetThreadPool()->get_io_context()));
        timer->expires_from_now(boost::posix_time::milliseconds(1000));
        RobotRaconteurNode::asio_async_wait(node, timer,
                                            boost::bind(&ManagedTransport_close_timed, boost::asio::placeholders::error,
                                                        impl, e->GetLocalEndpoint(), timer));
        return;
    }

    RR_SHARED_PTR<ITransportConnection> t;
    {
        boost::mutex::scoped_lock lock(impl->TransportConnections_lock);
        RR_UNORDERED_MAP<uint32_t, RR_SHARED_PTR<ITransportConnection> >::iterator e1 =
            impl->TransportConnections.find(e->GetLocalEndpoint());
        if (e1 == impl->TransportConnections.end())
            return;
        t = e1->second;
        impl->TransportConnections.erase(e1);
    }

    if (t)
    {
        try
        {
            t->Close();
        }
        catch (std::exception&)
        {}
    }
}

void ManagedTransport::SendMessage(const RR_INTRUSIVE_PTR<Message>& m)
{
    impl->GetConnection(m->header->SenderEndpoint)->SendMessage(m);
}

void ManagedTransport::AsyncSendMessage(
    const RR_INTRUSIVE_PTR<Message>& m,
    const boost::function<void(const RR_SHARED_PTR<RobotRaconteurException>&)>& handler)
{
    impl->GetConnection(m->header->SenderEndpoint)->AsyncSendMessage(m, handler);
}

void ManagedTransport::MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) { GetNode()->MessageReceived(m); }

void ManagedTransport::CheckConnection(uint32_t endpoint) { impl->GetConnection(endpoint)->CheckConnection(endpoint); }

void ManagedTransport::Close() { impl->Close(); }

void ManagedTransport::PeriodicCleanupTask() { impl->PeriodicCleanupTask(); }

uint32_t ManagedTransport::TransportCapability(boost::string_ref name)
{
    RR_UNUSED(name);
    return 0;
}

void ManagedTransport::AsyncGetDetectedNodes(
    const std::vector<std::string>& schemes,
    const boost::function<void(const RR_SHARED_PTR<std::vector<NodeDiscoveryInfo> >&)>& handler, int32_t timeout)
{
    impl->AsyncGetDetectedNodes(schemes, handler, timeout);
}

void ManagedTransport::LocalNodeServicesChanged() { impl->LocalNodeServicesChanged(); }

} // namespace RobotRaconteur
