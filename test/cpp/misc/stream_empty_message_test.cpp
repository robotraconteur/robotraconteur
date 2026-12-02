// Regression test: a message with no entries stopped the receive loop of a stream transport connection without
// closing it, so the connection stayed open but ignored every later message until the receive timeout.

#include <gtest/gtest.h>

#include <boost/asio.hpp>
#include <boost/shared_array.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

using namespace RobotRaconteur;
using boost::asio::ip::tcp;

namespace
{
void send_message(tcp::socket& s, const RR_INTRUSIVE_PTR<Message>& m)
{
    m->ComputeSize();
    boost::shared_array<uint8_t> buf(new uint8_t[m->header->MessageSize]);
    ArrayBinaryWriter w(buf.get(), 0, m->header->MessageSize);
    m->Write(w);
    boost::asio::write(s, boost::asio::buffer(buf.get(), m->header->MessageSize));
}
} // namespace

TEST(TcpTransport, ReceiveContinuesAfterEmptyMessage)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    RR_SHARED_PTR<TcpTransport> t = RR_MAKE_SHARED<TcpTransport>(node);
    t->StartServer(0, true);
    node->RegisterTransport(t);
    int32_t port = t->GetListenPort();

    RR_BOOST_ASIO_IO_CONTEXT ioc;
    tcp::socket s(ioc);
    s.connect(tcp::endpoint(boost::asio::ip::address_v4::loopback(), boost::numeric_cast<uint16_t>(port)));

    // A message with no entries
    RR_INTRUSIVE_PTR<Message> m1 = CreateMessage();
    m1->header = CreateMessageHeader();
    send_message(s, m1);

    // The connection must still answer a heartbeat request
    RR_INTRUSIVE_PTR<Message> m2 = CreateMessage();
    m2->header = CreateMessageHeader();
    m2->AddEntry(MessageEntryType_ConnectionTest, "");
    send_message(s, m2);

    s.non_blocking(true);
    size_t received = 0;
    boost::system::error_code ec;
    for (int i = 0; i < 500 && received < 4; i++)
    {
        char buf[4];
        size_t n = s.read_some(boost::asio::buffer(buf + received, 4 - received), ec);
        if (!ec)
        {
            received += n;
            continue;
        }
        if (ec != boost::asio::error::would_block)
            break;
        boost::this_thread::sleep(boost::posix_time::milliseconds(10));
    }
    EXPECT_EQ(received, 4u) << "no heartbeat response after the empty message: " << ec.message();

    node->Shutdown();
}
