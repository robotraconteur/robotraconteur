// Regression test: ASIOStreamBaseTransport::AsyncSendMessage only checked that the connection was open before taking
// send_lock. If Close() emptied the send queue in between, the message was queued on the closed connection. Its
// callback was never called, and a callback holding the owner of the connection, like a ClientContext, leaked both.

#include <gtest/gtest.h>

#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>
#include <RobotRaconteur/ASIOStreamBaseTransport.h>

using namespace RobotRaconteur;

namespace
{

class test_connection : public detail::ASIOStreamBaseTransport
{
  public:
    explicit test_connection(const RR_SHARED_PTR<RobotRaconteurNode>& node)
        : ASIOStreamBaseTransport(node)
    {
        connected.store(true);
    }

    RR_OVIRTUAL uint32_t GetLocalEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL uint32_t GetRemoteEndpoint() RR_OVERRIDE { return 0; }
    RR_OVIRTUAL void CheckConnection(uint32_t endpoint) RR_OVERRIDE { RR_UNUSED(endpoint); }
    RR_OVIRTUAL RR_SHARED_PTR<Transport> GetTransport() RR_OVERRIDE { return RR_SHARED_PTR<Transport>(); }
    RR_OVIRTUAL void MessageReceived(const RR_INTRUSIVE_PTR<Message>& m) RR_OVERRIDE { RR_UNUSED(m); }

    size_t queued() { return send_queue.size(); }

    // Do what Close() does to the connected flag and the send queue while another thread is in AsyncSendMessage,
    // waiting for send_lock after it found the connection open
    bool send_during_close(const RR_INTRUSIVE_PTR<Message>& m)
    {
        bool failed = false;
        boost::mutex::scoped_lock lock(send_lock);
        boost::thread t(boost::bind(&test_connection::try_send, this, m, &failed));
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        connected.store(false);
        send_queue.clear();
        lock.unlock();
        t.join();
        return failed;
    }

  protected:
    void try_send(const RR_INTRUSIVE_PTR<Message>& m, bool* failed);


    // Writes never complete, so later messages are queued
    RR_OVIRTUAL void async_write_some(
        const_buffers& b, const boost::function<void(const boost::system::error_code&, size_t)>& handler) RR_OVERRIDE
    {
        RR_UNUSED(b);
        RR_UNUSED(handler);
    }
    RR_OVIRTUAL void async_read_some(
        mutable_buffers& b, const boost::function<void(const boost::system::error_code&, size_t)>& handler) RR_OVERRIDE
    {
        RR_UNUSED(b);
        RR_UNUSED(handler);
    }
    RR_OVIRTUAL size_t available() RR_OVERRIDE { return 0; }
};

void send_handler(const RR_SHARED_PTR<RobotRaconteurException>& err) { RR_UNUSED(err); }

void test_connection::try_send(const RR_INTRUSIVE_PTR<Message>& m, bool* failed)
{
    try
    {
        AsyncSendMessage(m, &send_handler);
    }
    catch (ConnectionException&)
    {
        *failed = true;
    }
}

RR_INTRUSIVE_PTR<Message> make_message()
{
    RR_INTRUSIVE_PTR<Message> m = CreateMessage();
    m->header = CreateMessageHeader();
    m->entries.push_back(CreateMessageEntry(MessageEntryType_FunctionCallReq, "test"));
    return m;
}

} // namespace

TEST(StreamSendAfterClose, MessageNotQueuedOnClosedConnection)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    {
        RR_SHARED_PTR<test_connection> c = RR_MAKE_SHARED<test_connection>(node);
        c->AsyncSendMessage(make_message(), &send_handler);
        c->AsyncSendMessage(make_message(), &send_handler);
        ASSERT_EQ(c->queued(), 1u);

        EXPECT_TRUE(c->send_during_close(make_message()));
        EXPECT_EQ(c->queued(), 0u);
    }
    node->Shutdown();
}
