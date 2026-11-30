/**
 * @file Timer.h
 *
 * @author John Wason, PhD
 *
 * @copyright Copyright 2011-2020 Wason Technology, LLC
 *
 * @par License
 * Software License Agreement (Apache License)
 * @par
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * @par
 * http://www.apache.org/licenses/LICENSE-2.0
 * @par
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <boost/date_time.hpp>
#include "RobotRaconteur/DataTypes.h"

#ifndef ROBOTRACONTEUR_EMSCRIPTEN
#include <boost/thread.hpp>
#ifndef BOOST_ASIO_DISABLE_DEPRECATED_MSG
#define BOOST_ASIO_DISABLE_DEPRECATED_MSG
#define RR_BOOST_ASIO_DISABLE_DEPRECATED_MSG
#endif
#include <boost/asio/deadline_timer.hpp>
#ifdef RR_BOOST_ASIO_DISABLE_DEPRECATED_MSG
#undef RR_BOOST_ASIO_DISABLE_DEPRECATED_MSG
#undef BOOST_ASIO_DISABLE_DEPRECATED_MSG
#endif
#endif

#include <boost/system/error_code.hpp>

#pragma once

namespace RobotRaconteur
{

/**
 * @brief Timer event structure
 *
 * Contains information about the state of the timer. Passed to the
 * callback on invocation.
 *
 */
struct ROBOTRACONTEUR_CORE_API TimerEvent
{
    /** @brief true if timer has been stopped */
    bool stopped;
    /** @brief The last expected callback invocation time */
    boost::posix_time::ptime last_expected;
    /** @brief The real last callback invocation time */
    boost::posix_time::ptime last_real;
    /** @brief The current expected invocation time */
    boost::posix_time::ptime current_expected;
    /** @brief The current invocation time */
    boost::posix_time::ptime current_real;

    TimerEvent();
};

/**
 * @brief A timer to invoke a callback
 *
 * Timers invoke a callback at a specified rate. The timer
 * can either be one-short, or repeating.
 *
 * Use RobotRaconteurNode::CreateTimer() to create timers.
 *
 */
class ROBOTRACONTEUR_CORE_API Timer : private boost::noncopyable
{
  public:
    /**
     * @brief Start the timer
     *
     * Must be called after RobotRaconteurNode::CreateTimer()
     *
     */
    virtual void Start() = 0;

    /**
     * @brief Stop the timer
     *
     */
    virtual void Stop() = 0;

    /**
     * @brief Stop the timer without throwing an exception if the timer is not running
     *
     */
    virtual void TryStop() = 0;

    /**
     * @brief Get the period of the timer
     *
     * @return boost::posix_time::time_duration
     */
    virtual boost::posix_time::time_duration GetPeriod() = 0;

    /**
     * @brief Set the period of the timer
     *
     * @param period
     */
    virtual void SetPeriod(const boost::posix_time::time_duration& period) = 0;

    /**
     * @brief Check if timer is running
     *
     * @return true
     * @return false
     */
    virtual bool IsRunning() = 0;

    /**
     * @brief Clear the timer
     *
     * Releases the handler function. The handler of a repeating timer is otherwise kept until
     * the timer is destroyed; Stop(), TryStop() and node shutdown do not release it.
     *
     */
    virtual void Clear() = 0;

    virtual ~Timer() {}
};

class ROBOTRACONTEUR_CORE_API RobotRaconteurNode;

/**
 * @brief Rate to stabilize a loop
 *
 * Rate is used to stabilize the period of a loop. Use
 * RobotRaconteur::CreateRate() to create rates.
 *
 */
class ROBOTRACONTEUR_CORE_API Rate : private boost::noncopyable
{

  public:
    /**
     * @brief Sleep the calling thread until the current loop period expires
     *
     */
    virtual void Sleep() = 0;

    virtual ~Rate(){};
};

class ROBOTRACONTEUR_CORE_API WallRate : public Rate
{
  protected:
    RR_WEAK_PTR<RobotRaconteurNode> node;
    boost::posix_time::time_duration period;
    boost::posix_time::ptime start_time;
    boost::posix_time::ptime last_time;

#if !defined(ROBOTRACONTEUR_EMSCRIPTEN) && !defined(ROBOTRACONTEUR_WINDOWS)
    // TODO: at the next ABI change, use boost::asio::steady_timer. deadline_timer runs on the wall clock, so it is
    // only used with relative waits (expires_from_now)
    boost::asio::deadline_timer timer;
#endif

#ifdef ROBOTRACONTEUR_WINDOWS
    boost::shared_ptr<void> timer_handle;
#endif
#ifdef ROBOTRACONTEUR_LINUX
    timespec ts;
#endif

  public:
    WallRate(double frequency, const RR_SHARED_PTR<RobotRaconteurNode>& node = RR_SHARED_PTR<RobotRaconteurNode>());

    RR_OVIRTUAL void Sleep() RR_OVERRIDE;

    RR_OVIRTUAL ~WallRate() RR_OVERRIDE {}
};

class ROBOTRACONTEUR_CORE_API WallTimer : public Timer, public RR_ENABLE_SHARED_FROM_THIS<WallTimer>
{
  protected:
    boost::posix_time::time_duration period;
    boost::posix_time::ptime start_time;
    boost::posix_time::ptime actual_last_time;
    boost::posix_time::ptime last_time;
    bool oneshot;

    bool running;
    boost::mutex running_lock;

    boost::function<void(const TimerEvent&)> handler;

#ifndef ROBOTRACONTEUR_EMSCRIPTEN
    // TODO: at the next ABI change, use boost::asio::steady_timer. deadline_timer runs on the wall clock while node
    // time is steady, so it is armed with relative waits (expires_from_now) computed in node time
    RR_SHARED_PTR<boost::asio::deadline_timer> timer;
#else
    boost::initialized<long> em_timer;
    static std::map<void*, RR_SHARED_PTR<WallTimer> > em_timers;
#endif

    RR_WEAK_PTR<RobotRaconteurNode> node;

#ifndef ROBOTRACONTEUR_EMSCRIPTEN
    void timer_handler(const boost::system::error_code& ec);
    void timer_handler2(const boost::system::error_code& ec,
                        const RR_SHARED_PTR<boost::asio::deadline_timer>& wait_timer);
#else
    friend void timer_handler(void* userData);
    void timer_handler1();
    static void node_shutdown(RobotRaconteurNode* node);
#endif

  public:
    WallTimer(const boost::posix_time::time_duration& period, boost::function<void(const TimerEvent&)> handler,
              bool oneshot, const RR_SHARED_PTR<RobotRaconteurNode>& node = RR_SHARED_PTR<RobotRaconteurNode>());

    RR_OVIRTUAL void Start() RR_OVERRIDE;

    RR_OVIRTUAL void Stop() RR_OVERRIDE;

    RR_OVIRTUAL void TryStop() RR_OVERRIDE;

    RR_OVIRTUAL boost::posix_time::time_duration GetPeriod() RR_OVERRIDE;

    RR_OVIRTUAL void SetPeriod(const boost::posix_time::time_duration& period) RR_OVERRIDE;

    RR_OVIRTUAL bool IsRunning() RR_OVERRIDE;

    RR_OVIRTUAL void Clear() RR_OVERRIDE;

    RR_OVIRTUAL ~WallTimer() RR_OVERRIDE {}
};

#ifndef ROBOTRACONTEUR_NO_CXX11_TEMPLATE_ALIASES
/** @brief Convenience alias for Timer shared_ptr */
using TimerPtr = RR_SHARED_PTR<Timer>;
/** @brief Convenience alias for Rate shared_ptr */
using RatePtr = RR_SHARED_PTR<Rate>;
#endif

/**
 * @brief Sleep using high resolution timer provided by the OS
 *
 * Prefer to use RobotRaconteurNode::Sleep() instead which will use simulated time
 * if active.
 *
 * @param duration The duration to sleep
 */
void HighResolutionSleep(const boost::posix_time::time_duration& duration);

} // namespace RobotRaconteur
