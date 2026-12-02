// Copyright 2011-2020 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifdef ROBOTRACONTEUR_CORE_USE_STDAFX
#include "stdafx.h"
#endif

#include "RobotRaconteur/AutoResetEvent.h"

#include <boost/chrono/chrono.hpp>

#ifdef ROBOTRACONTEUR_WINDOWS
#include <windows.h>
#endif

namespace RobotRaconteur
{

#ifdef ROBOTRACONTEUR_WINDOWS
AutoResetEvent::AutoResetEvent()
{

    HANDLE* evp = new HANDLE[1];

    evp[0] = ::CreateEventW(NULL, false, false, NULL);
    if (!evp[0])
        throw InternalErrorException("Internal error creating event");

    ev = (void*)evp;
}

AutoResetEvent::~AutoResetEvent()
{
    ::CloseHandle(*((HANDLE*)ev));
    HANDLE* evp = (HANDLE*)ev;
    delete[](evp);
}

void AutoResetEvent::Set()
{
    if (!::SetEvent(*((HANDLE*)ev)))
    {
        throw InternalErrorException("Internal error setting event");
    }
}

void AutoResetEvent::Reset()
{
    if (!::ResetEvent(*((HANDLE*)ev)))
    {
        throw InternalErrorException("Internal error resetting event");
    }
}

void AutoResetEvent::WaitOne()
{
    DWORD waitres = ::WaitForSingleObject(*((HANDLE*)ev), INFINITE);

    if (waitres == WAIT_OBJECT_0 || waitres == WAIT_ABANDONED)
        return;

    throw InternalErrorException("Internal error waiting for event");
}

bool AutoResetEvent::WaitOne(int32_t timeout)
{
    // A negative timeout waits without timeout
    if (timeout < 0)
    {
        WaitOne();
        return true;
    }
    DWORD waitres = ::WaitForSingleObject(*((HANDLE*)ev), timeout);

    if (waitres == WAIT_OBJECT_0)
        return true;

    if (waitres == WAIT_TIMEOUT || waitres == WAIT_ABANDONED)
        return false;

    throw InternalErrorException("Internal error waiting for event");
}

#else

AutoResetEvent::AutoResetEvent() { m_bSet = false; }

AutoResetEvent::~AutoResetEvent() {}

void AutoResetEvent::Set()
{
    {
        boost::unique_lock<boost::mutex> lock(m_mutex);
        m_bSet = true;

        m_setCondition.notify_one();
    }
}

void AutoResetEvent::Reset()
{
    boost::unique_lock<boost::mutex> lock(m_mutex);
    m_bSet = false;
}

void AutoResetEvent::WaitOne()
{
    boost::unique_lock<boost::mutex> lock(m_mutex);
    while (!m_bSet)
    {
        m_setCondition.wait(lock);
    }

    m_bSet = false;
}

bool AutoResetEvent::WaitOne(int32_t timeout)
{
    // A negative timeout waits without timeout (as INFINITE does on Windows) instead of returning at once
    if (timeout < 0)
    {
        WaitOne();
        return true;
    }

    // Measure the timeout on the steady clock: a deadline on the wall clock moves when the system time is changed,
    // so a backward step would stretch the wait
    boost::chrono::steady_clock::time_point const deadline =
        boost::chrono::steady_clock::now() + boost::chrono::milliseconds(timeout);
    boost::unique_lock<boost::mutex> lock(m_mutex);
    while (!m_bSet)
    {
        boost::chrono::steady_clock::time_point const now = boost::chrono::steady_clock::now();
        if (now >= deadline)
            return false;
        m_setCondition.wait_for(lock, deadline - now);
    }

    m_bSet = false;
    return true;
}
#endif
} // namespace RobotRaconteur
