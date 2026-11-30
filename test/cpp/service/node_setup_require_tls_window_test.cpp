// Regression test: RobotRaconteurNodeSetup started the TCP server before applying require-tls (and the
// other TCP transport options). TcpTransportConnection copies require_tls when the connection is accepted, so a
// connection accepted in that window was served in plaintext for its whole life on a node configured to require TLS.
// The test connects and starts the connection from inside the setup, when the server reports that it started, and
// then sends a plaintext request; with require-tls in effect the node must close the connection instead of answering.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/asio.hpp>
#include <boost/thread.hpp>
#ifdef BOOST_WINDOWS
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <sys/time.h>
#endif

using namespace RobotRaconteur;

namespace
{
const uint16_t require_tls_window_port = 52641;

void require_tls_window_put16(std::string& b, uint16_t v) { b.append(reinterpret_cast<const char*>(&v), 2); }
void require_tls_window_put32(std::string& b, uint32_t v) { b.append(reinterpret_cast<const char*>(&v), 4); }
void require_tls_window_puts(std::string& b, const std::string& s)
{
    require_tls_window_put16(b, static_cast<uint16_t>(s.size()));
    b += s;
}

// A version 2 message with one entry and no elements (little endian, as on the test platforms)
std::string require_tls_window_message(uint16_t entry_type, const std::string& member_name)
{
    std::string entry;
    require_tls_window_put16(entry, entry_type);
    require_tls_window_put16(entry, 0);
    require_tls_window_puts(entry, "");
    require_tls_window_puts(entry, member_name);
    require_tls_window_put32(entry, 1);
    require_tls_window_put16(entry, 0);
    require_tls_window_puts(entry, "");
    require_tls_window_put16(entry, 0);
    std::string entry2;
    require_tls_window_put32(entry2, static_cast<uint32_t>(entry.size() + 4));
    entry2 += entry;

    std::string rest(16, '\x5a');      // sender NodeID
    rest += std::string(16, '\0');     // receiver NodeID (any)
    require_tls_window_put32(rest, 0); // sender endpoint
    require_tls_window_put32(rest, 0); // receiver endpoint
    require_tls_window_puts(rest, "");
    require_tls_window_puts(rest, "");
    require_tls_window_puts(rest, "");
    require_tls_window_put16(rest, 1);
    require_tls_window_put16(rest, 0);
    require_tls_window_put16(rest, 0);

    uint16_t header_size = static_cast<uint16_t>(12 + rest.size());
    std::string m = "RRAC";
    require_tls_window_put32(m, static_cast<uint32_t>(header_size + entry2.size()));
    require_tls_window_put16(m, 2);
    require_tls_window_put16(m, header_size);
    m += rest;
    m += entry2;
    return m;
}

class RequireTlsWindowLogHandler : public LogRecordHandler
{
  public:
    RR_WEAK_PTR<RobotRaconteurNode> server_node;
    RR_SHARED_PTR<RR_BOOST_ASIO_IO_CONTEXT> io;
    RR_SHARED_PTR<boost::asio::ip::tcp::socket> sock;
    bool fired;
    std::string connect_error;

    RequireTlsWindowLogHandler() : fired(false) {}

    RR_OVIRTUAL void HandleLogRecord(const RRLogRecord& record) RR_OVERRIDE
    {
        if (fired || record.Message.find("TcpTransport server started") == std::string::npos)
            return;
        fired = true;
        // The node calls the handler with the log handler lock held; stop logging so the accept does not wait on it
        RR_SHARED_PTR<RobotRaconteurNode> server_node1 = server_node.lock();
        if (server_node1)
            server_node1->SetLogLevel(RobotRaconteur_LogLevel_Warning);
        try
        {
            io = RR_MAKE_SHARED<RR_BOOST_ASIO_IO_CONTEXT>();
            sock = RR_SHARED_PTR<boost::asio::ip::tcp::socket>(new boost::asio::ip::tcp::socket(*io));
            sock->connect(
                boost::asio::ip::tcp::endpoint(boost::asio::ip::address_v4::loopback(), require_tls_window_port));
            // A client sends right away; the node creates the transport connection when the first bytes arrive
            boost::asio::write(
                *sock, boost::asio::buffer(require_tls_window_message(MessageEntryType_StreamOp, "CreateConnection")));
        }
        catch (std::exception& exp)
        {
            connect_error = exp.what();
            sock.reset();
            return;
        }
        // Give the node time to create the transport connection, still inside the setup
        boost::this_thread::sleep(boost::posix_time::milliseconds(500));
    }
};
} // namespace

TEST(RobotRaconteurService, NodeSetupRequireTlsWindow)
{
#ifdef ROBOTRACONTEUR_DISABLE_LOGGING
    return;
#else
    RR_SHARED_PTR<RobotRaconteurNode> server_node = RR_MAKE_SHARED<RobotRaconteurNode>();
    server_node->Init();
    RR_SHARED_PTR<RequireTlsWindowLogHandler> log_handler = RR_MAKE_SHARED<RequireTlsWindowLogHandler>();
    log_handler->server_node = server_node;
    server_node->SetLogRecordHandler(log_handler);

    std::vector<std::string> args;
    args.push_back("--robotraconteur-log-level=INFO");
    {
        RobotRaconteurNodeSetup setup(server_node, std::vector<RR_SHARED_PTR<ServiceFactory> >(),
                                      "node_setup_require_tls_window", require_tls_window_port,
                                      RobotRaconteurNodeSetupFlags_ENABLE_TCP_TRANSPORT |
                                          RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_START_SERVER |
                                          RobotRaconteurNodeSetupFlags_REQUIRE_TLS,
                                      0, args);
        server_node->SetLogRecordHandler(RR_SHARED_PTR<LogRecordHandler>());

        ASSERT_TRUE(log_handler->fired);
        ASSERT_TRUE(log_handler->sock) << "connect during node setup failed: " << log_handler->connect_error;
        boost::asio::ip::tcp::socket& s = *log_handler->sock;
#ifdef BOOST_WINDOWS
        DWORD tv = 3000;
        setsockopt(s.native_handle(), SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv));
#else
        struct timeval tv = {};
        tv.tv_sec = 3;
        setsockopt(s.native_handle(), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

        // Plaintext requests on a node that requires TLS: the node must close the connection without answering
        boost::system::error_code ec;
        boost::asio::write(s, boost::asio::buffer(require_tls_window_message(MessageEntryType_GetNodeInfo, "")), ec);
        bool got_node_info = false;
        while (!ec)
        {
            boost::array<uint8_t, 12> head = {};
            boost::asio::read(s, boost::asio::buffer(head), ec);
            if (ec)
                break;
            uint32_t size = 0;
            uint16_t header_size = 0;
            memcpy(&size, &head[4], 4);
            memcpy(&header_size, &head[10], 2);
            if (size < 12 || size > 1024 * 1024 || header_size + 6U > size)
                break;
            std::vector<uint8_t> rest(size - 12);
            boost::asio::read(s, boost::asio::buffer(rest), ec);
            if (ec)
                break;
            uint16_t entry_type = 0;
            memcpy(&entry_type, &rest[header_size - 12 + 4], 2);
            if (entry_type == MessageEntryType_GetNodeInfoRet)
            {
                got_node_info = true;
                break;
            }
        }
        EXPECT_FALSE(got_node_info) << "a connection accepted during node setup was served without TLS";
        log_handler->sock.reset();
    }
    server_node->Shutdown();
#endif
}
