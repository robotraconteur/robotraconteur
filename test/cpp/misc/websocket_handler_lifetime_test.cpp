// Regression test: websocket_stream moved the caller's handler out of its shared handler_wrapper when a read
// completed. The connection is kept alive by that handler, so if the next layer read completed in another thread
// before async_read_some on the next layer returned, the connection and the websocket_stream could be destroyed while
// the thread that started the read still held next_layer_lock.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>
#include <boost/type_traits/decay.hpp>

#include "RobotRaconteur/TcpTransport.h"
#include "websocket_stream.hpp"

namespace
{

struct connection;

// Returns the first two bytes of a masked frame. The read of the rest of the frame header fails, and the failure is
// handled in another thread before async_read_some returns.
class failing_stream
{
  public:
    typedef failing_stream lowest_layer_type;
#if BOOST_ASIO_VERSION >= 101200
    typedef RR_BOOST_ASIO_IO_CONTEXT::executor_type executor_type;
#endif

    explicit failing_stream(RR_BOOST_ASIO_IO_CONTEXT& ioc) : reads(0), released_during_read(false), ioc_(ioc) {}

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
        if (reads++ == 0)
        {
            const char header[] = {'\x82', '\x85'};
            size_t n = boost::asio::buffer_copy(buffers, boost::asio::buffer(header, sizeof(header)));
            complete(h, boost::system::error_code(), n);
            return;
        }
        complete(h, boost::asio::error::eof, 0);
        boost::thread t(boost::bind(&failing_stream::run, this));
        t.join();
        released_during_read = conn.expired();
    }

    void run()
    {
        while (ioc_.poll_one() > 0)
        {}
    }

    int reads;
    bool released_during_read;
    RR_WEAK_PTR<connection> conn;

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
};

typedef RobotRaconteur::detail::websocket_stream<failing_stream&> ws_t;

// Owns the websocket, and is kept alive only by the handlers of its operations, like TcpTransportConnection
struct connection
{
    explicit connection(failing_stream& s) : ws(RR_MAKE_SHARED<ws_t>(boost::ref(s))) {}
    RR_SHARED_PTR<ws_t> ws;
    uint8_t buf[16];
};

void read_handler(const RR_SHARED_PTR<connection>& c, int* called, const boost::system::error_code& ec, size_t n)
{
    RR_UNUSED(c);
    RR_UNUSED(n);
    if (ec)
        (*called)++;
}

} // namespace

TEST(WebSocketHandlerLifetime, ReadCompletesBeforeCallReturns)
{
    RR_BOOST_ASIO_IO_CONTEXT ioc;
    failing_stream s(ioc);
    int called = 0;
    {
        RR_SHARED_PTR<connection> c = RR_MAKE_SHARED<connection>(boost::ref(s));
        s.conn = c;
        boost::function<void(const boost::system::error_code&, size_t)> h =
            boost::bind(&read_handler, c, &called, RR_BOOST_PLACEHOLDERS(_1), RR_BOOST_PLACEHOLDERS(_2));
        c->ws->async_read_some(boost::asio::buffer(c->buf), h);
    }
    // Run the handler of the first read. It starts the second read, which completes in another thread
    ASSERT_EQ(ioc.run_one(), 1u);
    EXPECT_EQ(s.reads, 2);
    EXPECT_EQ(called, 1);
    EXPECT_FALSE(s.released_during_read);
    EXPECT_TRUE(s.conn.expired());
}
