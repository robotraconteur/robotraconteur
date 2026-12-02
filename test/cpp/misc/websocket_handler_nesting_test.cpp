// Regression test: every partial read in the websocket handshake (and in a frame header or control frame payload)
// re-bound the boost::function handler with boost::protect(handler), and converting the protected bind back to a
// boost::function wrapped it again. A peer sending one byte per TCP segment grew the handler chain by one layer per
// byte: copying it on each read made the handshake quadratic in CPU (8 KiB took ~16 s instead of ~0.1 s), and its
// recursive destructor used ~400 KiB of stack. Each case feeds 1 byte per read on a thread with a 256 KiB stack.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <boost/function.hpp>
#include <boost/thread.hpp>
#include <boost/type_traits/decay.hpp>

#include <string>
#include <vector>

#include "RobotRaconteur/TcpTransport.h"
#include "websocket_stream.hpp"

namespace
{

// In-memory stream that completes every read with at most one byte of the scripted input, and every write in full
class one_byte_stream
{
  public:
    typedef one_byte_stream lowest_layer_type;
#if BOOST_ASIO_VERSION >= 101200
    typedef RR_BOOST_ASIO_IO_CONTEXT::executor_type executor_type;
#endif

    one_byte_stream(RR_BOOST_ASIO_IO_CONTEXT& ioc, const std::string& input) : ioc_(ioc), input_(input), pos_(0) {}

    lowest_layer_type& lowest_layer() { return *this; }
#if BOOST_ASIO_VERSION >= 101200
    executor_type get_executor() { return ioc_.get_executor(); }
#else
    RR_BOOST_ASIO_IO_CONTEXT& get_io_service() { return ioc_; }
#endif
    void close() {}

    template <typename MutableBufferSequence, typename Handler>
    void async_read_some(const MutableBufferSequence& buffers, BOOST_ASIO_MOVE_ARG(Handler) handler)
    {
        typename boost::decay<Handler>::type h(handler);
        if (pos_ >= input_.size())
        {
            complete(h, boost::asio::error::eof, 0);
            return;
        }
        size_t n = boost::asio::buffer_copy(buffers, boost::asio::buffer(input_.data() + pos_, 1));
        pos_ += n;
        complete(h, boost::system::error_code(), n);
    }

    template <typename ConstBufferSequence, typename Handler>
    void async_write_some(const ConstBufferSequence& buffers, BOOST_ASIO_MOVE_ARG(Handler) handler)
    {
        typename boost::decay<Handler>::type h(handler);
        complete(h, boost::system::error_code(), boost::asio::buffer_size(buffers));
    }

  private:
    template <typename H>
    void complete(H h, const boost::system::error_code& ec, size_t n)
    {
        boost::asio::detail::binder2<H, boost::system::error_code, std::size_t> b(h, ec, n);
#if BOOST_ASIO_VERSION >= 101200
        boost::asio::post(ioc_, b);
#else
        ioc_.post(b);
#endif
    }

    RR_BOOST_ASIO_IO_CONTEXT& ioc_;
    std::string input_;
    size_t pos_;
};

typedef RobotRaconteur::detail::websocket_stream<one_byte_stream&> ws_t;

const char* const protocol = "robotraconteur.robotraconteur.com";

struct result
{
    bool done;
    bool error;
    result() : done(false), error(false) {}
    void server(const std::string& p, const boost::system::error_code& ec)
    {
        RR_UNUSED(p);
        done = true;
        error = !!ec;
    }
    void client(const boost::system::error_code& ec)
    {
        done = true;
        error = !!ec;
    }
    void read(const boost::system::error_code& ec, size_t n)
    {
        RR_UNUSED(n);
        done = true;
        error = !!ec;
    }
};

std::string unterminated_header(const std::string& first_line)
{
    // Fills the 8 KiB handshake buffer without a header terminator
    return first_line + std::string(8000, 'X');
}

enum case_t
{
    case_server,
    case_client,
    case_ping_payload
};

void run_case(case_t c, result* r)
{
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    std::string input;
    if (c == case_server)
    {
        input = unterminated_header("GET / HTTP/1.1\r\n");
    }
    else if (c == case_client)
    {
        input = unterminated_header("HTTP/1.1 101 Switching Protocols\r\n");
    }
    else
    {
        // Valid client request, then a masked ping frame with an 8000 byte payload (the control frame limit is 8 KiB)
        input = "GET / HTTP/1.1\r\nHost: localhost\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Protocol: " +
                std::string(protocol) + "\r\nSec-WebSocket-Version: 13\r\n\r\n";
        const char hdr[] = {'\x89', '\xfe', '\x1f', '\x40', '\x00', '\x00', '\x00', '\x00'};
        input.append(hdr, sizeof(hdr));
        input.append(8000, 'p');
    }
    one_byte_stream s(ioc, input);
    ws_t ws(s);
    std::vector<std::string> origins;
    if (c == case_server)
    {
        ws.async_server_handshake(
            protocol, origins, boost::bind(&result::server, r, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
    }
    else if (c == case_client)
    {
        ws.async_client_handshake("ws://localhost:2355/", protocol,
                                  boost::bind(&result::client, r, RR_BOOST_PLACEHOLDERS(_1)));
    }
    else
    {
        result hs;
        ws.async_server_handshake(
            protocol, origins, boost::bind(&result::server, &hs, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
        while (!hs.done && ioc.run_one() > 0)
        {}
        if (!hs.done || hs.error)
            return;
        std::vector<uint8_t> buf(16);
        ws.async_read_some(boost::asio::buffer(&buf[0], buf.size()),
                           boost::bind(&result::read, r, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2)));
        // The io_context stopped when it ran out of work after the handshake
#if BOOST_ASIO_VERSION < 101200
        ioc.reset();
#else
        ioc.restart();
#endif
        ioc.run();
        return;
    }
    ioc.run();
}

void run_on_small_stack(case_t c, result* r)
{
    boost::thread::attributes attrs;
    attrs.set_stack_size(256 * 1024);
    boost::thread t(attrs, boost::bind(&run_case, c, r));
    t.join();
}

} // namespace

TEST(WebSocketHandlerNesting, ServerHandshakeOneBytePerRead)
{
    result r;
    run_on_small_stack(case_server, &r);
    EXPECT_TRUE(r.done);
    EXPECT_TRUE(r.error);
}

TEST(WebSocketHandlerNesting, ClientHandshakeOneBytePerRead)
{
    result r;
    run_on_small_stack(case_client, &r);
    EXPECT_TRUE(r.done);
    EXPECT_TRUE(r.error);
}

TEST(WebSocketHandlerNesting, PingPayloadOneBytePerRead)
{
    result r;
    run_on_small_stack(case_ping_payload, &r);
    // The ping is answered internally; the read then ends at EOF
    EXPECT_TRUE(r.done);
}
