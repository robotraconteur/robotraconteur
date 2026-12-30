// Regression test: websocket_stream kept the unsent data of a write in a member. When a write completed after the next
// write had started, its byte count was compared to the data of the next write, and part of the next write was sent
// again. A client connecting with rrs+ws starts the TLS handshake when the STARTTLS response is received, which can be
// before the write of the STARTTLS request has completed, and the connect failed.

#include <gtest/gtest.h>

#include <vector>

#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <boost/function.hpp>

#include "RobotRaconteur/TcpTransport.h"
#include "websocket_stream.hpp"
#include "websocket_test_compat.h"

using boost::asio::ip::tcp;

namespace
{
// Stream that records the writes, so the test can complete them later
class manual_write_socket
{
  public:
    typedef tcp::socket::lowest_layer_type lowest_layer_type;

    struct pending_write
    {
        size_t len;
        boost::function<void(const boost::system::error_code&, size_t)> handler;
    };
    std::vector<pending_write> writes;

    manual_write_socket(tcp::socket& s) : s_(s) {}

    lowest_layer_type& lowest_layer() { return s_.lowest_layer(); }
#if BOOST_ASIO_VERSION >= 101200
    typedef tcp::socket::executor_type executor_type;
    executor_type get_executor() { return s_.get_executor(); }
#else
    RR_BOOST_ASIO_IO_CONTEXT& get_io_service() { return s_.get_io_service(); }
#endif

    template <typename MutableBufferSequence, typename Handler>
    void async_read_some(const MutableBufferSequence& buffers, Handler handler)
    {
        s_.async_read_some(buffers, handler);
    }

    template <typename ConstBufferSequence, typename Handler>
    void async_write_some(const ConstBufferSequence& buffers, Handler handler)
    {
        pending_write w;
        w.len = boost::asio::buffer_size(buffers);
        w.handler = handler;
        writes.push_back(w);
    }

    void complete(size_t i, size_t n)
    {
        boost::function<void(const boost::system::error_code&, size_t)> h = writes.at(i).handler;
        h(boost::system::error_code(), n);
    }

  private:
    tcp::socket& s_;
};
} // namespace

TEST(WebSocketStream, LateWriteCompletion)
{
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::socket s(ioc);
    manual_write_socket sock(s);
    RobotRaconteur::detail::websocket_stream<manual_write_socket&> ws(sock);

    std::vector<uint8_t> data1(10);
    std::vector<uint8_t> data2(100);
    RobotRaconteur::const_buffers b1;
    RobotRaconteur::const_buffers b2;
    b1.push_back(boost::asio::buffer(data1));
    b2.push_back(boost::asio::buffer(data2));

    bool done1 = false;
    bool done2 = false;
    boost::system::error_code ec1;
    boost::system::error_code ec2;
    size_t n1 = 0;
    size_t n2 = 0;
    ws.async_write_some(b1, websocket_test::make_ec_size_handler(done1, ec1, &n1));
    ws.async_write_some(b2, websocket_test::make_ec_size_handler(done2, ec2, &n2));
    ASSERT_EQ(sock.writes.size(), 2U);

    // The first write was sent completely
    sock.complete(0, sock.writes[0].len);
    EXPECT_EQ(sock.writes.size(), 2U);

    // The second write is sent in two parts
    size_t len2 = sock.writes[1].len;
    sock.complete(1, 60);
    ASSERT_EQ(sock.writes.size(), 3U);
    EXPECT_EQ(sock.writes[2].len, len2 - 60);
    sock.complete(2, len2 - 60);
    EXPECT_EQ(sock.writes.size(), 3U);

    ioc.run();
    EXPECT_TRUE(done1);
    EXPECT_FALSE(ec1);
    EXPECT_EQ(n1, data1.size());
    EXPECT_TRUE(done2);
    EXPECT_FALSE(ec2);
    EXPECT_EQ(n2, data2.size());
}
