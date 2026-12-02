// Regression test: the clock_nanosleep loops in HighResolutionSleep and WallRate::Sleep retried on every
// error. A negative duration made tv_nsec negative, clock_nanosleep returned EINVAL every time, and the caller spun at
// 100% CPU without returning. A negative duration must return at once.

#include <gtest/gtest.h>
#include <RobotRaconteur.h>

#include <boost/thread.hpp>
#include <cstdlib>

using namespace RobotRaconteur;

namespace
{
void negative_sleep() { HighResolutionSleep(boost::posix_time::seconds(-2)); }
} // namespace

TEST(RobotRaconteurMisc, HighResolutionSleepNegativeDuration)
{
    boost::thread th(&negative_sleep);
    if (!th.try_join_for(boost::chrono::seconds(5)))
    {
        ADD_FAILURE() << "HighResolutionSleep with a negative duration did not return";
        std::_Exit(1);
    }

    // A normal sleep still sleeps
    boost::posix_time::ptime t0 = boost::posix_time::microsec_clock::universal_time();
    HighResolutionSleep(boost::posix_time::milliseconds(20));
    EXPECT_GE((boost::posix_time::microsec_clock::universal_time() - t0).total_milliseconds(), 15);
}
