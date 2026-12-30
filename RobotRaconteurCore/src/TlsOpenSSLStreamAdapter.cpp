// Copyright 2011-2020 Wason Technology, LLC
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

#ifdef ROBOTRACONTEUR_CORE_USE_STDAFX
#include "stdafx.h"
#endif

#include "TlsOpenSSLStreamAdapter.h"
#include "RobotRaconteur/Error.h"

#include <algorithm>
#include <boost/foreach.hpp>
#include <openssl/err.h>

namespace RobotRaconteur
{
namespace detail
{
// Adapt the handler of a handshake or shutdown, which does not have a byte count
static void TlsOpenSSLAsyncStreamAdapter_call_handler(
    const boost::function<void(const boost::system::error_code&)>& handler, const boost::system::error_code& ec,
    size_t bytes_transferred)
{
    RR_UNUSED(bytes_transferred);
    handler(ec);
}

// The same error that boost::asio::ssl::stream reports if the connection closes without a TLS close_notify message
static boost::system::error_code TlsOpenSSLAsyncStreamAdapter_truncated()
{
    // Older versions of Boost do not have stream_truncated, and OpenSSL 1.1 does not have SSL_R_SHORT_READ
#if BOOST_ASIO_VERSION >= 101200 || !defined(SSL_R_SHORT_READ)
    return boost::asio::ssl::error::stream_truncated;
#else
    return boost::system::error_code(ERR_PACK(ERR_LIB_SSL, 0, SSL_R_SHORT_READ),
                                     boost::asio::error::get_ssl_category());
#endif
}

void TlsOpenSSLAsyncStreamAdapter_ASIO_adapter::close() { next_layer_.close(); }

// init() initializes the other members
// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
TlsOpenSSLAsyncStreamAdapter::TlsOpenSSLAsyncStreamAdapter(RR_BOOST_ASIO_IO_CONTEXT& _io_context,
                                                           const boost::shared_ptr<OpenSSLAuthContext>& context,
                                                           direction_type direction, boost::string_ref servername,
                                                           const next_layer_read_type& async_read_some,
                                                           const next_layer_write_type& async_write_some,
                                                           const boost::function<void()>& close)
    : _io_context(_io_context), _async_read_some(async_read_some), _async_write_some(async_write_some), _close(close),
      auth_context(context),
      ssl_context(direction == server ? context->GetServerCredentials() : context->GetClientCredentials()),
      direction(direction), asio_adapter(*this)
{
    // Nodes are identified by NodeID, so the server name is not sent
    RR_UNUSED(servername);
    init("");
}

TlsOpenSSLAsyncStreamAdapter::TlsOpenSSLAsyncStreamAdapter(RR_BOOST_ASIO_IO_CONTEXT& _io_context,
                                                           const boost::shared_ptr<boost::asio::ssl::context>& context,
                                                           direction_type direction, boost::string_ref servername,
                                                           const next_layer_read_type& async_read_some,
                                                           const next_layer_write_type& async_write_some,
                                                           const boost::function<void()>& close)
    : _io_context(_io_context), _async_read_some(async_read_some), _async_write_some(async_write_some), _close(close),
      ssl_context(context), direction(direction), asio_adapter(*this)
{
    init(servername);
}
// NOLINTEND(cppcoreguidelines-pro-type-member-init)

void TlsOpenSSLAsyncStreamAdapter::init(boost::string_ref servername)
{
    open = true;
    handshake_complete = false;
    receiving = false;
    sending = false;
    send_buffer_pos = 0;
    sent_count = 0;
    recv_buffer = boost::shared_array<uint8_t>(new uint8_t[recv_buffer_size]);

    ERR_clear_error();
    ssl = boost::shared_ptr<SSL>(::SSL_new(ssl_context->native_handle()), &::SSL_free);
    recv_bio = ::BIO_new(::BIO_s_mem());
    send_bio = ::BIO_new(::BIO_s_mem());
    if (!ssl || !recv_bio || !send_bio)
    {
        ::BIO_free(recv_bio);
        ::BIO_free(send_bio);
        throw SystemResourceException("Could not initialize TLS stream");
    }
    // An empty BIO means that more data is needed, not the end of the stream
    BIO_set_mem_eof_return(recv_bio, -1);
    BIO_set_mem_eof_return(send_bio, -1);
    ::SSL_set_bio(ssl.get(), recv_bio, send_bio);
    SSL_set_mode(ssl.get(), SSL_MODE_RELEASE_BUFFERS);

    if (direction == server)
    {
        ::SSL_set_accept_state(ssl.get());
        // Always request an optional client certificate. The plaintext "mutualauth"
        // STARTTLS flag can be stripped in transit, so it must not control the request.
        ::SSL_set_verify(ssl.get(), SSL_VERIFY_PEER, ::SSL_CTX_get_verify_callback(ssl_context->native_handle()));
        // With peer verification on, OpenSSL refuses to resume a session (as .NET clients do) unless a
        // session id context is set
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const unsigned char rr_tls_sid_ctx[] = "RobotRaconteurTcpTransport";
        ::SSL_set_session_id_context(ssl.get(), rr_tls_sid_ctx, sizeof(rr_tls_sid_ctx) - 1);
    }
    else
    {
        ::SSL_set_connect_state(ssl.get());
        if (!servername.empty())
        {
            std::string servername1(servername.begin(), servername.end());
            // A failure is not fatal, the server uses its default certificate
            SSL_set_tlsext_host_name(ssl.get(), servername1.c_str());
        }
    }
}

void TlsOpenSSLAsyncStreamAdapter::async_handshake(
    const boost::function<void(const boost::system::error_code&)>& handler)
{
    boost::mutex::scoped_lock lock(stream_lock);
    boost::function<void(const boost::system::error_code&, size_t)> handler1 = boost::bind(
        &TlsOpenSSLAsyncStreamAdapter_call_handler, handler, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2));
    if (handshake_handler || handshake_complete)
    {
        post(handler1, boost::asio::error::already_started, 0);
        return;
    }
    handshake_handler = handler1;
    advance();
}

void TlsOpenSSLAsyncStreamAdapter::async_write_some(
    const const_buffers& b, const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    boost::mutex::scoped_lock lock(stream_lock);
    if (write_handler)
    {
        post(handler, boost::asio::error::already_started, 0);
        return;
    }

    write_buffer.clear();
    BOOST_FOREACH (const boost::asio::const_buffer& b1, b)
    {
        const uint8_t* data = RR_BOOST_ASIO_BUFFER_CAST(const uint8_t*, b1);
        size_t n = (std::min)(boost::asio::buffer_size(b1), static_cast<size_t>(max_write_size) - write_buffer.size());
        write_buffer.insert(write_buffer.end(), data, data + n);
    }
    if (write_buffer.empty())
    {
        post(handler, boost::system::error_code(), 0);
        return;
    }
    write_handler = handler;
    advance();
}

void TlsOpenSSLAsyncStreamAdapter::async_read_some(
    const mutable_buffers& b, const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    boost::mutex::scoped_lock lock(stream_lock);
    if (read_handler)
    {
        post(handler, boost::asio::error::already_started, 0);
        return;
    }

    BOOST_FOREACH (const boost::asio::mutable_buffer& b1, b)
    {
        if (boost::asio::buffer_size(b1) > 0)
        {
            read_buffer = b1;
            read_handler = handler;
            advance();
            return;
        }
    }
    post(handler, boost::system::error_code(), 0);
}

void TlsOpenSSLAsyncStreamAdapter::async_shutdown(
    const boost::function<void(const boost::system::error_code&)>& handler)
{
    boost::mutex::scoped_lock lock(stream_lock);
    boost::system::error_code ec;
    if (!open)
    {
        ec = boost::asio::error::operation_aborted;
    }
    else if (handshake_complete)
    {
        ERR_clear_error();
        int res = ::SSL_shutdown(ssl.get());
        // Zero means that the message was sent, and the peer has not sent its own yet
        if (res < 0)
            needs_input(res, ec);
    }
    post_after_flush(boost::bind(&TlsOpenSSLAsyncStreamAdapter_call_handler, handler, RR_BOOST_PLACEHOLDERS(_1),
                                 RR_BOOST_PLACEHOLDERS(_2)),
                     ec, 0);
    advance();
}

void TlsOpenSSLAsyncStreamAdapter::close()
{
    boost::mutex::scoped_lock lock(stream_lock);
    open = false;
    _close();
    // Complete the operations that are not waiting for the next layer
    advance();
}

bool TlsOpenSSLAsyncStreamAdapter::VerifyRemoteNodeCertificate(const NodeID& remote_node)
{
    boost::mutex::scoped_lock lock(stream_lock);
    if (!auth_context || !handshake_complete)
        return false;
    return auth_context->VerifyRemoteNodeCertificate(ssl.get(), remote_node);
}

bool TlsOpenSSLAsyncStreamAdapter::VerifyRemoteHostnameCertificate(boost::string_ref hostname)
{
    RR_UNUSED(hostname);
    boost::mutex::scoped_lock lock(stream_lock);
    return !auth_context && handshake_complete && (::SSL_get_verify_mode(ssl.get()) & SSL_VERIFY_PEER) != 0;
}

void TlsOpenSSLAsyncStreamAdapter::advance()
{
    if (!open)
    {
        if (!recv_error)
            recv_error = boost::asio::error::operation_aborted;
        if (!send_error)
            send_failed(boost::asio::error::operation_aborted);
    }

    // An operation needs more input if it is still pending after it has been advanced
    bool needs_read = advance_handshake();
    needs_read = advance_write() || needs_read;
    needs_read = advance_read() || needs_read;

    start_next_layer_write();
    post_flushed();
    if (needs_read)
        start_next_layer_read();
}

bool TlsOpenSSLAsyncStreamAdapter::needs_input(int result, boost::system::error_code& ec)
{
    int err = ::SSL_get_error(ssl.get(), result);
    if (err == SSL_ERROR_WANT_READ)
    {
        if (!recv_error)
            return true;
        ec = recv_error;
    }
    else if (err == SSL_ERROR_ZERO_RETURN)
    {
        ec = boost::asio::error::eof;
    }
    else
    {
        unsigned long err1 = ::ERR_get_error();
        ec = err1 != 0 ? boost::system::error_code(static_cast<int>(err1), boost::asio::error::get_ssl_category())
                       : TlsOpenSSLAsyncStreamAdapter_truncated();
    }
    return false;
}

bool TlsOpenSSLAsyncStreamAdapter::advance_handshake()
{
    if (!handshake_handler)
        return false;

    boost::system::error_code ec = send_error;
    if (!ec)
    {
        ERR_clear_error();
        int res = ::SSL_do_handshake(ssl.get());
        if (res == 1)
            handshake_complete = true;
        else if (needs_input(res, ec))
            return true;
    }

    // Send the last handshake message or the alert before calling the handler
    post_after_flush(handshake_handler, ec, 0);
    handshake_handler.clear();
    return false;
}

bool TlsOpenSSLAsyncStreamAdapter::advance_write()
{
    if (!write_handler)
        return false;

    boost::system::error_code ec = send_error;
    size_t n = 0;
    if (!ec && !handshake_complete)
    {
        ec = boost::asio::error::not_connected;
    }
    if (!ec)
    {
        // The memory BIO takes all the data, so this only waits if a renegotiation needs input. The buffer is not
        // changed until the write completes, as required to retry it.
        ERR_clear_error();
        int res = ::SSL_write(ssl.get(), &write_buffer[0], static_cast<int>(write_buffer.size()));
        if (res > 0)
            n = static_cast<size_t>(res);
        else if (needs_input(res, ec))
            return true;
    }

    post_after_flush(write_handler, ec, n);
    write_handler.clear();
    return false;
}

bool TlsOpenSSLAsyncStreamAdapter::advance_read()
{
    if (!read_handler)
        return false;

    boost::system::error_code ec;
    size_t n = 0;
    if (!open)
    {
        ec = boost::asio::error::operation_aborted;
    }
    else if (!handshake_complete)
    {
        ec = boost::asio::error::not_connected;
    }
    else
    {
        // This may also produce data to send, such as the response to a key update
        ERR_clear_error();
        size_t len = (std::min)(boost::asio::buffer_size(read_buffer), static_cast<size_t>(max_write_size));
        int res = ::SSL_read(ssl.get(), RR_BOOST_ASIO_BUFFER_CAST(uint8_t*, read_buffer), static_cast<int>(len));
        if (res > 0)
            n = static_cast<size_t>(res);
        else if (needs_input(res, ec))
            return true;
    }

    post(read_handler, ec, n);
    read_handler.clear();
    return false;
}

void TlsOpenSSLAsyncStreamAdapter::start_next_layer_read()
{
    if (receiving || recv_error)
        return;

    mutable_buffers b;
    b.push_back(boost::asio::buffer(recv_buffer.get(), recv_buffer_size));
    receiving = true;
    _async_read_some(b, boost::bind(&TlsOpenSSLAsyncStreamAdapter::next_layer_read_done, shared_from_this(),
                                    boost::asio::placeholders::error, boost::asio::placeholders::bytes_transferred));
}

void TlsOpenSSLAsyncStreamAdapter::start_next_layer_write()
{
    if (sending || send_error)
        return;

    if (send_buffer_pos == send_buffer.size())
    {
        send_buffer_pos = 0;
        send_buffer.resize(BIO_ctrl_pending(send_bio));
        if (send_buffer.empty())
            return;
        ::BIO_read(send_bio, &send_buffer[0], static_cast<int>(send_buffer.size()));
    }

    const_buffers b;
    b.push_back(boost::asio::buffer(&send_buffer[send_buffer_pos], send_buffer.size() - send_buffer_pos));
    sending = true;
    _async_write_some(b, boost::bind(&TlsOpenSSLAsyncStreamAdapter::next_layer_write_done, shared_from_this(),
                                     boost::asio::placeholders::error, boost::asio::placeholders::bytes_transferred));
}

void TlsOpenSSLAsyncStreamAdapter::next_layer_read_done(const boost::system::error_code& ec, size_t bytes_transferred)
{
    boost::mutex::scoped_lock lock(stream_lock);
    receiving = false;
    if (ec || bytes_transferred == 0)
    {
        // The data received before the end of the stream has already been processed
        recv_error = (!ec || ec == boost::asio::error::eof) ? TlsOpenSSLAsyncStreamAdapter_truncated() : ec;
    }
    else if (::BIO_write(recv_bio, recv_buffer.get(), static_cast<int>(bytes_transferred)) !=
             static_cast<int>(bytes_transferred))
    {
        recv_error = boost::asio::error::no_memory;
    }
    advance();
}

void TlsOpenSSLAsyncStreamAdapter::next_layer_write_done(const boost::system::error_code& ec, size_t bytes_transferred)
{
    boost::mutex::scoped_lock lock(stream_lock);
    sending = false;
    if (ec)
    {
        send_failed(ec);
    }
    else
    {
        send_buffer_pos += bytes_transferred;
        sent_count += bytes_transferred;
    }
    advance();
}

void TlsOpenSSLAsyncStreamAdapter::send_failed(const boost::system::error_code& ec)
{
    send_error = ec;
    BOOST_FOREACH (flush_handler& h, flush_handlers)
    {
        // Keep the original reason if the operation has already failed
        if (!h.ec)
        {
            h.ec = ec;
            h.bytes_transferred = 0;
        }
    }
}

void TlsOpenSSLAsyncStreamAdapter::post(const boost::function<void(const boost::system::error_code&, size_t)>& handler,
                                        const boost::system::error_code& ec, size_t bytes_transferred)
{
    RR_BOOST_ASIO_POST(_io_context, boost::bind(handler, ec, bytes_transferred));
}

void TlsOpenSSLAsyncStreamAdapter::post_after_flush(
    const boost::function<void(const boost::system::error_code&, size_t)>& handler, const boost::system::error_code& ec,
    size_t bytes_transferred)
{
    flush_handler h;
    h.send_pos = sent_count + (send_buffer.size() - send_buffer_pos) + BIO_ctrl_pending(send_bio);
    h.handler = handler;
    h.ec = ec;
    h.bytes_transferred = bytes_transferred;
    flush_handlers.push_back(h);
}

void TlsOpenSSLAsyncStreamAdapter::post_flushed()
{
    while (!flush_handlers.empty() && (send_error || flush_handlers.front().send_pos <= sent_count))
    {
        flush_handler h = flush_handlers.front();
        flush_handlers.pop_front();
        post(h.handler, h.ec, h.bytes_transferred);
    }
}
} // namespace detail
} // namespace RobotRaconteur
