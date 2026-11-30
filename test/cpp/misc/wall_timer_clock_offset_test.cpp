// Regression test: WallTimer armed its boost::asio::deadline_timer, which runs on the wall clock, with an
// absolute expiry computed in node time. Node time is the wall clock at node start plus steady elapsed time, so it
// drifts from the wall clock by the size of any later wall clock step (for example an NTP correction at boot). After a
// forward step a periodic timer fired back to back until it caught up; after a backward step it stalled for the size
// of the step. The test makes node time differ from the wall clock by an hour with a time provider and checks that a
// periodic timer still fires at its period.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/thread.hpp>

using namespace RobotRaconteur;

namespace
{
// Intra transport that also provides the node's time, an offset away from the wall clock
class ClockOffsetTransport : public IntraTransport, public ITransportTimeProvider
{
  public:
    boost::posix_time::time_duration offset;
    boost::posix_time::ptime sync_time;

    ClockOffsetTransport(const RR_SHARED_PTR<RobotRaconteurNode>& node, const boost::posix_time::time_duration& offset)
        : IntraTransport(node), offset(offset)
    {
        sync_time = NowUTC();
    }

    RR_OVIRTUAL boost::posix_time::ptime NowUTC() RR_OVERRIDE
    {
        return boost::posix_time::microsec_clock::universal_time() + offset;
    }
    RR_OVIRTUAL TimeSpec NowTimeSpec() RR_OVERRIDE { return TimeSpec(); }
    RR_OVIRTUAL boost::posix_time::ptime NowNodeTime() RR_OVERRIDE { return NowUTC(); }
    RR_OVIRTUAL boost::posix_time::ptime NodeSyncTimeUTC() RR_OVERRIDE { return sync_time; }
    RR_OVIRTUAL TimeSpec NodeSyncTimeSpec() RR_OVERRIDE { return TimeSpec(); }
    RR_OVIRTUAL RR_SHARED_PTR<Timer> CreateTimer(const boost::posix_time::time_duration& duration,
                                                 const boost::function<void(const TimerEvent&)>& handler,
                                                 bool oneshot) RR_OVERRIDE
    {
        return RR_MAKE_SHARED<WallTimer>(duration, handler, oneshot, GetNode());
    }
    RR_OVIRTUAL RR_SHARED_PTR<Rate> CreateRate(double frequency) RR_OVERRIDE
    {
        return RR_MAKE_SHARED<WallRate>(frequency, GetNode());
    }
    RR_OVIRTUAL void Sleep(const boost::posix_time::time_duration& duration) RR_OVERRIDE
    {
        HighResolutionSleep(duration);
    }
    RR_OVIRTUAL RR_SHARED_PTR<AutoResetEvent> CreateAutoResetEvent() RR_OVERRIDE
    {
        return RR_MAKE_SHARED<AutoResetEvent>();
    }
};

void clock_offset_timer_handler(boost::atomic<int>* count, const TimerEvent& ev)
{
    if (!ev.stopped)
        (*count)++;
}

int clock_offset_count_events(const boost::posix_time::time_duration& offset)
{
    RR_SHARED_PTR<RobotRaconteurNode> node = RR_MAKE_SHARED<RobotRaconteurNode>();
    node->Init();
    RR_SHARED_PTR<ClockOffsetTransport> t = RR_MAKE_SHARED<ClockOffsetTransport>(node, offset);
    node->RegisterTransport(t);

    boost::atomic<int> count(0);
    RR_SHARED_PTR<Timer> timer =
        node->CreateTimer(boost::posix_time::milliseconds(100),
                          boost::bind(&clock_offset_timer_handler, &count, RR_BOOST_PLACEHOLDERS(_1)));
    timer->Start();
    boost::this_thread::sleep(boost::posix_time::milliseconds(1050));
    timer->TryStop();
    int n = count.load();
    node->Shutdown();
    return n;
}
} // namespace

TEST(RobotRaconteurMisc, WallTimerNodeTimeBehindWallClock)
{
    // Node time an hour behind the wall clock, as after a forward wall clock step: about 10 events, not thousands
    int n = clock_offset_count_events(boost::posix_time::hours(-1));
    EXPECT_GE(n, 5);
    EXPECT_LE(n, 20);
}

TEST(RobotRaconteurMisc, WallTimerNodeTimeAheadOfWallClock)
{
    // Node time an hour ahead of the wall clock, as after a backward wall clock step: the timer must not stall
    int n = clock_offset_count_events(boost::posix_time::hours(1));
    EXPECT_GE(n, 5);
    EXPECT_LE(n, 20);
}
