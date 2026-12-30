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

#include "RobotRaconteur/RobotRaconteurConfig.h"
#include <string>
#include <vector>
#include <list>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/bind/bind.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/function.hpp>
#include <boost/noncopyable.hpp>
#include <boost/shared_array.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread.hpp>
#include <boost/utility/string_ref.hpp>
#include "RobotRaconteur/DataTypes.h"
#include "RobotRaconteur/NodeID.h"
#include "OpenSSLAuthContext.h"

#pragma once

namespace RobotRaconteur
{
namespace detail
{
class TlsOpenSSLAsyncStreamAdapter;

// Presents a TlsOpenSSLAsyncStreamAdapter as an asio stream, so a websocket_stream can use it as the next layer
class TlsOpenSSLAsyncStreamAdapter_ASIO_adapter
{
    TlsOpenSSLAsyncStreamAdapter& next_layer_;

  public:
    typedef TlsOpenSSLAsyncStreamAdapter lowest_layer_type;
    typedef TlsOpenSSLAsyncStreamAdapter next_layer_type;

    TlsOpenSSLAsyncStreamAdapter_ASIO_adapter(TlsOpenSSLAsyncStreamAdapter& next_layer) : next_layer_(next_layer) {}

    template <typename MutableBufferSequence>
    void async_read_some(const MutableBufferSequence& buffers,
                         const boost::function<void(const boost::system::error_code&, size_t)>& handler);

    template <typename ConstBufferSequence>
    void async_write_some(const ConstBufferSequence& buffers,
                          const boost::function<void(const boost::system::error_code&, size_t)>& handler);

    // boost::asio::buffer() returns a const_buffer that is not a container in newer Boost versions
    void async_write_some(const boost::asio::const_buffer& buffer,
                          const boost::function<void(const boost::system::error_code&, size_t)>& handler);

    void close();

    TlsOpenSSLAsyncStreamAdapter& lowest_layer() { return next_layer_; }
};

// TLS stream using OpenSSL, with the same interface as TlsSchannelAsyncStreamAdapter.
//
// OpenSSL only reads and writes memory BIOs. This class moves the encrypted data between the BIOs and the next layer.
// stream_lock is held for every use of the SSL object and of the next layer, including close(), so the stream can be
// used from any thread. Handlers are always posted, and are never called with stream_lock locked.
//
// One handshake, one read, and one write may be pending at a time.
class TlsOpenSSLAsyncStreamAdapter : public boost::enable_shared_from_this<TlsOpenSSLAsyncStreamAdapter>,
                                     boost::noncopyable
{
  public:
    enum direction_type
    {
        null,
        client,
        server
    };

    typedef boost::function<void(mutable_buffers&,
                                 boost::function<void(const boost::system::error_code& error, size_t)>)>
        next_layer_read_type;
    typedef boost::function<void(const_buffers&, boost::function<void(const boost::system::error_code& error, size_t)>)>
        next_layer_write_type;

    // Stream between nodes. Uses the node certificates of context
    TlsOpenSSLAsyncStreamAdapter(RR_BOOST_ASIO_IO_CONTEXT& _io_context,
                                 const boost::shared_ptr<OpenSSLAuthContext>& context, direction_type direction,
                                 boost::string_ref servername, const next_layer_read_type& async_read_some,
                                 const next_layer_write_type& async_write_some, const boost::function<void()>& close);

    // Stream using any TLS context, for HTTPS. The context of a client must verify the certificate and host name of the
    // server
    TlsOpenSSLAsyncStreamAdapter(RR_BOOST_ASIO_IO_CONTEXT& _io_context,
                                 const boost::shared_ptr<boost::asio::ssl::context>& context, direction_type direction,
                                 boost::string_ref servername, const next_layer_read_type& async_read_some,
                                 const next_layer_write_type& async_write_some, const boost::function<void()>& close);

    void async_handshake(const boost::function<void(const boost::system::error_code&)>& handler);

    void async_write_some(const const_buffers& b,
                          const boost::function<void(const boost::system::error_code&, size_t)>& handler);

    void async_read_some(const mutable_buffers& b,
                         const boost::function<void(const boost::system::error_code&, size_t)>& handler);

    // Send the TLS close_notify message. Does not close the next layer
    void async_shutdown(const boost::function<void(const boost::system::error_code&)>& handler);

    // Close the next layer. Pending operations complete with an error
    void close();

    bool VerifyRemoteNodeCertificate(const NodeID& remote_node);

    // For an HTTPS stream, the host name is checked by the verify callback of the context during the handshake
    bool VerifyRemoteHostnameCertificate(boost::string_ref hostname);

    // The server always requests an optional client certificate, so this has no effect
    void set_mutual_auth(bool mutual_auth) { RR_UNUSED(mutual_auth); }

    TlsOpenSSLAsyncStreamAdapter_ASIO_adapter& get_asio_adapter() { return asio_adapter; }

    typedef TlsOpenSSLAsyncStreamAdapter lowest_layer_type;
    typedef TlsOpenSSLAsyncStreamAdapter next_layer_type;

#if BOOST_ASIO_VERSION >= 101200
    typedef RR_BOOST_ASIO_IO_CONTEXT::executor_type executor_type;
    executor_type get_executor() { return _io_context.get_executor(); }
#else
    boost::asio::io_service& get_io_service() { return _io_context; }
#endif

  protected:
    enum
    {
        // Encrypted data read from the next layer at a time. Holds a full TLS record
        recv_buffer_size = 17 * 1024,
        // Plain text encrypted for one write at a time. A larger write completes with fewer bytes
        max_write_size = 64 * 1024
    };

    // A handler to post once all the encrypted data produced so far has been sent
    struct flush_handler
    {
        uint64_t send_pos;
        boost::function<void(const boost::system::error_code&, size_t)> handler;
        boost::system::error_code ec;
        size_t bytes_transferred;

        flush_handler() : send_pos(0), bytes_transferred(0) {}
    };

    void init(boost::string_ref servername);

    // The functions below must be called with stream_lock locked

    // Run the pending operations as far as possible, then start the next layer operations they need
    void advance();
    bool advance_handshake();
    bool advance_write();
    bool advance_read();
    // Check the result of an SSL function. Returns true if it must be retried after more data has been received,
    // otherwise sets ec to the reason it failed
    bool needs_input(int result, boost::system::error_code& ec);
    void start_next_layer_read();
    void start_next_layer_write();
    void send_failed(const boost::system::error_code& ec);
    void post(const boost::function<void(const boost::system::error_code&, size_t)>& handler,
              const boost::system::error_code& ec, size_t bytes_transferred);
    void post_after_flush(const boost::function<void(const boost::system::error_code&, size_t)>& handler,
                          const boost::system::error_code& ec, size_t bytes_transferred);
    void post_flushed();

    void next_layer_read_done(const boost::system::error_code& ec, size_t bytes_transferred);
    void next_layer_write_done(const boost::system::error_code& ec, size_t bytes_transferred);

    RR_BOOST_ASIO_IO_CONTEXT& _io_context;
    boost::mutex stream_lock;

    next_layer_read_type _async_read_some;
    next_layer_write_type _async_write_some;
    boost::function<void()> _close;

    boost::shared_ptr<OpenSSLAuthContext> auth_context;
    boost::shared_ptr<boost::asio::ssl::context> ssl_context;
    boost::shared_ptr<SSL> ssl;
    // Owned by ssl
    BIO* recv_bio;
    BIO* send_bio;

    direction_type direction;
    bool open;
    bool handshake_complete;

    boost::shared_array<uint8_t> recv_buffer;
    bool receiving;
    // Set when the next layer can not receive any more data
    boost::system::error_code recv_error;

    std::vector<uint8_t> send_buffer;
    size_t send_buffer_pos;
    bool sending;
    // Number of encrypted bytes taken by the next layer
    uint64_t sent_count;
    // Set when the next layer can not send any more data
    boost::system::error_code send_error;
    std::list<flush_handler> flush_handlers;

    boost::function<void(const boost::system::error_code&, size_t)> handshake_handler;

    boost::function<void(const boost::system::error_code&, size_t)> read_handler;
    boost::asio::mutable_buffer read_buffer;

    boost::function<void(const boost::system::error_code&, size_t)> write_handler;
    std::vector<uint8_t> write_buffer;

    TlsOpenSSLAsyncStreamAdapter_ASIO_adapter asio_adapter;
};

template <typename MutableBufferSequence>
void TlsOpenSSLAsyncStreamAdapter_ASIO_adapter::async_read_some(
    const MutableBufferSequence& buffers,
    const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    mutable_buffers b;
    b.push_back(boost::asio::detail::buffer_sequence_adapter<boost::asio::mutable_buffer, MutableBufferSequence>::first(
        buffers));
    next_layer_.async_read_some(b, handler);
}

template <typename ConstBufferSequence>
void TlsOpenSSLAsyncStreamAdapter_ASIO_adapter::async_write_some(
    const ConstBufferSequence& buffers, const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    const_buffers b(buffers.begin(), buffers.end());
    next_layer_.async_write_some(b, handler);
}

inline void TlsOpenSSLAsyncStreamAdapter_ASIO_adapter::async_write_some(
    const boost::asio::const_buffer& buffer,
    const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    const_buffers b;
    b.push_back(buffer);
    next_layer_.async_write_some(b, handler);
}
} // namespace detail
} // namespace RobotRaconteur
