// Tests for TlsOpenSSLAsyncStreamAdapter. It replaced a boost::asio::ssl::stream that was not protected against a write
// starting in one thread while another thread continued a read on the same SSL object. Connections with traffic in both
// directions dropped with "decryption failed or bad record mac".

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <boost/asio.hpp>
#include <boost/atomic.hpp>
#include <boost/bind/bind.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/function.hpp>
#include <boost/make_shared.hpp>
#include <boost/thread.hpp>

#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

#include "RobotRaconteur/RobotRaconteurConfig.h"
#include "TlsOpenSSLStreamAdapter.h"

using RobotRaconteur::const_buffers;
using RobotRaconteur::mutable_buffers;

typedef boost::asio::ip::tcp tcp;
typedef RobotRaconteur::detail::TlsOpenSSLAsyncStreamAdapter tls_stream;

namespace
{
// Use a new self-signed certificate and key
bool use_self_signed_certificate(SSL_CTX* ctx)
{
    EVP_PKEY* pkey = NULL;
    EVP_PKEY_CTX* kctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, NULL);
    bool ok = kctx && EVP_PKEY_keygen_init(kctx) > 0 && EVP_PKEY_CTX_set_rsa_keygen_bits(kctx, 2048) > 0 &&
              EVP_PKEY_keygen(kctx, &pkey) > 0;
    EVP_PKEY_CTX_free(kctx);
    if (!ok)
        return false;
    X509* x = X509_new();
    ASN1_INTEGER_set(X509_get_serialNumber(x), 1);
    X509_gmtime_adj(X509_get_notBefore(x), 0);
    X509_gmtime_adj(X509_get_notAfter(x), 3600);
    X509_set_pubkey(x, pkey);
    X509_NAME* name = X509_NAME_new();
    X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, reinterpret_cast<const unsigned char*>("tls-stream-test"), -1,
                               -1, 0);
    X509_set_subject_name(x, name);
    X509_set_issuer_name(x, name);
    X509_NAME_free(name);
    ok = X509_sign(x, pkey, EVP_sha256()) > 0 && SSL_CTX_use_certificate(ctx, x) == 1 &&
         SSL_CTX_use_PrivateKey(ctx, pkey) == 1;
    X509_free(x);
    EVP_PKEY_free(pkey);
    return ok;
}

void socket_read(const boost::shared_ptr<tcp::socket>& socket, mutable_buffers& b,
                 const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    socket->async_read_some(b, handler);
}

void socket_write(const boost::shared_ptr<tcp::socket>& socket, const_buffers& b,
                  const boost::function<void(const boost::system::error_code&, size_t)>& handler)
{
    socket->async_write_some(b, handler);
}

void socket_close(const boost::shared_ptr<tcp::socket>& socket)
{
    boost::system::error_code ec;
    socket->close(ec);
}

boost::shared_ptr<tls_stream> make_stream(RR_BOOST_ASIO_IO_CONTEXT& ioc, const boost::shared_ptr<tcp::socket>& socket,
                                          const boost::shared_ptr<boost::asio::ssl::context>& ctx,
                                          tls_stream::direction_type direction)
{
    return boost::make_shared<tls_stream>(
        boost::ref(ioc), ctx, direction, "",
        boost::bind(&socket_read, socket, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)),
        boost::bind(&socket_write, socket, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)),
        boost::bind(&socket_close, socket));
}

// Reads and writes continuously, and checks the received data
class connection : public boost::enable_shared_from_this<connection>
{
  public:
    boost::shared_ptr<tcp::socket> socket;
    boost::shared_ptr<tls_stream> stream;
    boost::atomic<size_t> received;
    boost::atomic<bool> failed;

    connection(RR_BOOST_ASIO_IO_CONTEXT& ioc)
        : socket(new tcp::socket(ioc)), received(0), failed(false), ioc(ioc), closed(false),
          read_buf(4096), write_buf(3000), write_pos(0)
    {}

    void handshake(const boost::shared_ptr<boost::asio::ssl::context>& ctx, tls_stream::direction_type direction)
    {
        stream = make_stream(ioc, socket, ctx, direction);
        stream->async_handshake(
            boost::bind(&connection::handshake_done, shared_from_this(), boost::asio::placeholders::error));
    }

    void close()
    {
        {
            boost::mutex::scoped_lock lock(this_lock);
            closed = true;
        }
        stream->close();
    }

    std::string error_message()
    {
        boost::mutex::scoped_lock lock(this_lock);
        return error;
    }

  private:
    void handshake_done(const boost::system::error_code& ec)
    {
        if (ec)
        {
            fail(ec);
            return;
        }
        read();
        write();
    }

    void read()
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed)
            return;
        boost::function<void(const boost::system::error_code&, size_t)> h =
            boost::bind(&connection::read_done, shared_from_this(), boost::asio::placeholders::error,
                        boost::asio::placeholders::bytes_transferred);
        mutable_buffers b;
        b.push_back(boost::asio::buffer(read_buf));
        stream->async_read_some(b, h);
    }

    void read_done(const boost::system::error_code& ec, size_t n)
    {
        if (ec)
        {
            fail(ec);
            return;
        }
        for (size_t i = 0; i < n; i++)
        {
            if (read_buf[i] != static_cast<char>((received + i) % 251))
            {
                fail(boost::asio::error::invalid_argument);
                return;
            }
        }
        received += n;
        read();
    }

    void write()
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed)
            return;
        boost::function<void(const boost::system::error_code&, size_t)> h =
            boost::bind(&connection::write_done, shared_from_this(), boost::asio::placeholders::error,
                        boost::asio::placeholders::bytes_transferred);
        for (size_t i = 0; i < write_buf.size(); i++)
            write_buf[i] = static_cast<char>((write_pos + i) % 251);
        const_buffers b;
        b.push_back(boost::asio::buffer(write_buf));
        stream->async_write_some(b, h);
    }

    void write_done(const boost::system::error_code& ec, size_t n)
    {
        if (ec)
        {
            fail(ec);
            return;
        }
        write_pos += n;
        write();
    }

    void fail(const boost::system::error_code& ec)
    {
        boost::mutex::scoped_lock lock(this_lock);
        if (closed || failed)
            return;
        error = ec.message();
        failed = true;
    }

    RR_BOOST_ASIO_IO_CONTEXT& ioc;
    boost::mutex this_lock;
    bool closed;
    std::string error;
    std::vector<char> read_buf;
    std::vector<char> write_buf;
    size_t write_pos;
};

void run_io(RR_BOOST_ASIO_IO_CONTEXT* ioc) { ioc->run(); }

void save_error(const boost::system::error_code& ec, boost::system::error_code* ret) { *ret = ec; }

// Two connected streams, run by the test thread
class stream_pair
{
  public:
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    boost::shared_ptr<tls_stream> client;
    boost::shared_ptr<tls_stream> server;
    boost::shared_ptr<tcp::socket> server_socket;
    std::vector<char> read_buf;

    stream_pair() : read_buf(100) {}

    void connect()
    {
        boost::shared_ptr<boost::asio::ssl::context> server_ctx =
            boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
        boost::shared_ptr<boost::asio::ssl::context> client_ctx =
            boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
        ASSERT_TRUE(use_self_signed_certificate(server_ctx->native_handle()));
        tcp::acceptor acceptor(ioc, tcp::endpoint(boost::asio::ip::address_v4::loopback(), 0));
        boost::shared_ptr<tcp::socket> client_socket(new tcp::socket(ioc));
        server_socket.reset(new tcp::socket(ioc));
        client_socket->connect(acceptor.local_endpoint());
        acceptor.accept(*server_socket);
        client = make_stream(ioc, client_socket, client_ctx, tls_stream::client);
        server = make_stream(ioc, server_socket, server_ctx, tls_stream::server);
        boost::system::error_code client_ec = boost::asio::error::would_block;
        boost::system::error_code server_ec = boost::asio::error::would_block;
        client->async_handshake(boost::bind(&save_error, boost::asio::placeholders::error, &client_ec));
        server->async_handshake(boost::bind(&save_error, boost::asio::placeholders::error, &server_ec));
        run();
        ASSERT_FALSE(client_ec) << client_ec.message();
        ASSERT_FALSE(server_ec) << server_ec.message();
    }

    void run()
    {
#if BOOST_ASIO_VERSION >= 101200
        ioc.restart();
#else
        ioc.reset();
#endif
        ioc.run();
    }

    // The error is would_block until the read completes
    void start_client_read(boost::system::error_code& ec)
    {
        ec = boost::asio::error::would_block;
        mutable_buffers b;
        b.push_back(boost::asio::buffer(read_buf));
        client->async_read_some(b, boost::bind(&save_error, boost::asio::placeholders::error, &ec));
    }
};
} // namespace

TEST(TlsOpenSSLStreamAdapter, ConcurrentReadWrite)
{
    boost::shared_ptr<boost::asio::ssl::context> server_ctx =
        boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
    boost::shared_ptr<boost::asio::ssl::context> client_ctx =
        boost::make_shared<boost::asio::ssl::context>(boost::asio::ssl::context::sslv23);
    ASSERT_TRUE(use_self_signed_certificate(server_ctx->native_handle()));

    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::acceptor acceptor(ioc, tcp::endpoint(boost::asio::ip::address_v4::loopback(), 0));

    std::vector<boost::shared_ptr<connection> > connections;
    for (int i = 0; i < 4; i++)
    {
        boost::shared_ptr<connection> client = boost::make_shared<connection>(boost::ref(ioc));
        boost::shared_ptr<connection> server = boost::make_shared<connection>(boost::ref(ioc));
        client->socket->connect(acceptor.local_endpoint());
        acceptor.accept(*server->socket);
        client->handshake(client_ctx, tls_stream::client);
        server->handshake(server_ctx, tls_stream::server);
        connections.push_back(client);
        connections.push_back(server);
    }

    boost::thread_group threads;
    for (int i = 0; i < 4; i++)
        threads.create_thread(boost::bind(&run_io, &ioc));

    // Without the fix the connections fail within a few seconds
    bool failed = false;
    for (int i = 0; i < 50 && !failed; i++)
    {
        boost::this_thread::sleep(boost::posix_time::milliseconds(100));
        for (size_t j = 0; j < connections.size(); j++)
            failed = failed || connections[j]->failed;
    }

    for (size_t j = 0; j < connections.size(); j++)
    {
        EXPECT_FALSE(connections[j]->failed) << connections[j]->error_message();
        EXPECT_GT(connections[j]->received.load(), 0U);
    }
    for (size_t j = 0; j < connections.size(); j++)
        connections[j]->close();

    // The pending operations complete with an error when the sockets close, and run() returns
    threads.join_all();
}

// close_notify from the peer is a clean end of the stream
TEST(TlsOpenSSLStreamAdapter, Shutdown)
{
    stream_pair p;
    ASSERT_NO_FATAL_FAILURE(p.connect());
    boost::system::error_code read_ec;
    boost::system::error_code shutdown_ec = boost::asio::error::would_block;
    p.start_client_read(read_ec);
    p.server->async_shutdown(boost::bind(&save_error, boost::asio::placeholders::error, &shutdown_ec));
    p.run();
    EXPECT_FALSE(shutdown_ec) << shutdown_ec.message();
    EXPECT_EQ(read_ec, boost::system::error_code(boost::asio::error::eof));
}

// The connection ends without close_notify
TEST(TlsOpenSSLStreamAdapter, Truncated)
{
    stream_pair p;
    ASSERT_NO_FATAL_FAILURE(p.connect());
    boost::system::error_code ec;
    p.start_client_read(ec);
    p.server_socket->shutdown(tcp::socket::shutdown_send);
    p.run();
    EXPECT_TRUE(ec);
    EXPECT_NE(ec, boost::system::error_code(boost::asio::error::would_block));
    EXPECT_NE(ec, boost::system::error_code(boost::asio::error::eof));
}

// Unencrypted data in the stream
TEST(TlsOpenSSLStreamAdapter, InvalidData)
{
    stream_pair p;
    ASSERT_NO_FATAL_FAILURE(p.connect());
    boost::system::error_code ec;
    p.start_client_read(ec);
    boost::asio::write(*p.server_socket, boost::asio::buffer(std::string(100, 'x')));
    p.run();
    EXPECT_TRUE(ec);
    EXPECT_NE(ec, boost::system::error_code(boost::asio::error::would_block));
    EXPECT_NE(ec, boost::system::error_code(boost::asio::error::eof));
}

// close() completes a pending read, and operations started after it fail
TEST(TlsOpenSSLStreamAdapter, Close)
{
    stream_pair p;
    ASSERT_NO_FATAL_FAILURE(p.connect());
    boost::system::error_code ec;
    p.start_client_read(ec);
    p.client->close();
    p.client->close();
    p.run();
    EXPECT_EQ(ec, boost::system::error_code(boost::asio::error::operation_aborted));

    p.start_client_read(ec);
    boost::system::error_code write_ec = boost::asio::error::would_block;
    const_buffers b;
    b.push_back(boost::asio::buffer("data", 4));
    p.client->async_write_some(b, boost::bind(&save_error, boost::asio::placeholders::error, &write_ec));
    p.run();
    EXPECT_EQ(ec, boost::system::error_code(boost::asio::error::operation_aborted));
    EXPECT_EQ(write_ec, boost::system::error_code(boost::asio::error::operation_aborted));
}
