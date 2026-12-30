// Regression test: LocalMessageTap returned from its accept handlers on any accept error (for example EMFILE)
// without starting the next accept, so the tap accepted no more connections.

#include <gtest/gtest.h>

#include <cstdlib>
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>

#include <vector>

#include <boost/asio.hpp>
#include <boost/filesystem.hpp>
#include <boost/thread.hpp>

#include <RobotRaconteur.h>

using namespace RobotRaconteur;
typedef boost::asio::local::stream_protocol local_protocol;

TEST(LocalMessageTap, AcceptContinuesAfterAcceptError)
{
    // A private user run dir: other tests (LocalTransportTmpUserRunDirSecure) remove the default
    // /tmp/robotraconteur-run-<uid> while ctest runs them in parallel, which deleted the tap socket.
    // Under /tmp rather than TMPDIR: the tap socket path must fit in sun_path (108 bytes), and TMPDIR can be long
    // (Gentoo's ebuild sets /var/tmp/portage/<category>/<package>/temp)
    boost::filesystem::path run_base =
        boost::filesystem::path("/tmp") / boost::filesystem::unique_path("rr-tap-%%%%%%%%");
    boost::filesystem::create_directories(run_base);
    boost::filesystem::permissions(run_base, boost::filesystem::owner_all);
    ASSERT_EQ(setenv("ROBOTRACONTEUR_USER_RUN_DIR", run_base.string().c_str(), 1), 0);

    std::string tap_name = "rr_tap_accept_error_test_" + NodeID::NewUniqueID().ToString("N");
    RR_SHARED_PTR<LocalMessageTap> tap = RR_MAKE_SHARED<LocalMessageTap>(tap_name);
    tap->Open();

    boost::filesystem::path sock_path =
        NodeDirectoriesUtil::GetDefaultNodeDirectories().user_run_dir / "tap" / "log" / (tap_name + ".sock");
    local_protocol::endpoint ep(sock_path.string());

    RR_BOOST_ASIO_IO_CONTEXT ioc;
    local_protocol::socket s1(ioc);
    s1.open();
    local_protocol::socket s2(ioc);
    s2.open();

    // Use up all file descriptors so the tap's accept() fails with EMFILE
    struct rlimit old_limit;
    ASSERT_EQ(getrlimit(RLIMIT_NOFILE, &old_limit), 0);
    int probe = open("/dev/null", O_RDONLY);
    ASSERT_GE(probe, 0);
    struct rlimit new_limit = old_limit;
    new_limit.rlim_cur = static_cast<rlim_t>(probe) + 16;
    ASSERT_EQ(setrlimit(RLIMIT_NOFILE, &new_limit), 0);
    std::vector<int> fill;
    fill.push_back(probe);
    while (true)
    {
        int fd = open("/dev/null", O_RDONLY);
        if (fd < 0)
            break;
        fill.push_back(fd);
    }

    boost::system::error_code connect_ec;
    s1.connect(ep, connect_ec);
    boost::this_thread::sleep(boost::posix_time::milliseconds(1000));

    for (size_t i = 0; i < fill.size(); i++)
    {
        close(fill[i]);
    }
    ASSERT_EQ(setrlimit(RLIMIT_NOFILE, &old_limit), 0);
    ASSERT_FALSE(connect_ec) << connect_ec.message();
    boost::this_thread::sleep(boost::posix_time::milliseconds(500));

    // The tap must still accept a connection and send it log records
    s2.connect(ep);
    s2.non_blocking(true);

    RRLogRecord record;
    record.Level = RobotRaconteur_LogLevel_Info;
    record.Component = RobotRaconteur_LogComponent_Default;
    record.Endpoint = 0;
    record.SourceLine = 0;
    record.Message = "tap accept error test";
    record.Time = boost::posix_time::microsec_clock::universal_time();

    bool received = false;
    for (int i = 0; i < 100 && !received; i++)
    {
        tap->RecordLogRecord(record);
        boost::this_thread::sleep(boost::posix_time::milliseconds(50));
        char buf[4096];
        boost::system::error_code ec;
        size_t n = s2.read_some(boost::asio::buffer(buf, sizeof(buf)), ec);
        received = !ec && n > 0;
    }
    EXPECT_TRUE(received) << "connection made after the accept error received no log records";

    tap->Close();
    unsetenv("ROBOTRACONTEUR_USER_RUN_DIR");
    boost::system::error_code rm_ec;
    boost::filesystem::remove_all(run_base, rm_ec);
}

// Regression test: the tap thread removed its socket files on close with the throwing boost::filesystem::remove(). An
// error, for example because the file was already gone, left the thread as an exception and aborted the process.
TEST(LocalMessageTap, CloseIgnoresSocketFileRemoveError)
{
    boost::filesystem::path run_base =
        boost::filesystem::path("/tmp") / boost::filesystem::unique_path("rr-tap-%%%%%%%%");
    boost::filesystem::create_directories(run_base);
    boost::filesystem::permissions(run_base, boost::filesystem::owner_all);
    ASSERT_EQ(setenv("ROBOTRACONTEUR_USER_RUN_DIR", run_base.string().c_str(), 1), 0);

    std::string tap_name = "rr_tap_close_error_test_" + NodeID::NewUniqueID().ToString("N");
    RR_SHARED_PTR<LocalMessageTap> tap = RR_MAKE_SHARED<LocalMessageTap>(tap_name);
    tap->Open();

    // Replace a socket file with a directory that is not empty, so removing it always fails
    boost::filesystem::path sock_path =
        NodeDirectoriesUtil::GetDefaultNodeDirectories().user_run_dir / "tap" / "all" / (tap_name + ".sock");
    ASSERT_TRUE(boost::filesystem::remove(sock_path));
    boost::filesystem::create_directories(sock_path / "not_empty");

    tap->Close();
    // Close() does not wait for the thread that removes the files
    boost::this_thread::sleep(boost::posix_time::milliseconds(500));

    unsetenv("ROBOTRACONTEUR_USER_RUN_DIR");
    boost::system::error_code rm_ec;
    boost::filesystem::remove_all(run_base, rm_ec);
}
