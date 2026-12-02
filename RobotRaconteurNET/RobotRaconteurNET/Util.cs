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

using System;
using System.Collections;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.IO;
using System.Reflection;
using System.Linq;
using System.Threading.Tasks;

namespace RobotRaconteur
{

class WrappedRobotRaconteurExceptionHelper : RobotRaconteurExceptionHelper
{

    public WrappedRobotRaconteurExceptionHelper() : base()
    {}

    public override void SetRobotRaconteurException(HandlerErrorInfo error)
    {
        using (MessageEntry e = new MessageEntry())
        {
            Exception ex = RobotRaconteurExceptionUtil.ErrorInfoToException(error);
            RobotRaconteurNETPINVOKE.SWIGPendingException.Set(ex);
        }
    }
}

/// <summary>
/// Custom LogRecordHandler that sends log records to a callback function
/// </summary>
public class UserLogRecordHandler : UserLogRecordHandlerBase
{
    class UserLogRecordHandlerDirectorNET : UserLogRecordHandlerDirector
    {
        public UserLogRecordHandlerDirectorNET(Action<RRLogRecord> handler)
        {
            this.handler = handler;
        }

        Action<RRLogRecord> handler;
        public override void HandleLogRecord(RRLogRecord record)
        {
            handler?.Invoke(record);
        }
    }

    /// <summary>
    /// Construct a UserLogRecordHandler with a specified callback. Use RobotRaconteurNode.SetRecordLogRecordHandler()
    /// to set the record handler.
    /// </summary>
    /// <remarks>None</remarks>
    /// <param name="handler">The callback to receive log records</param>
    public UserLogRecordHandler(Action<RRLogRecord> handler)
    {
        UserLogRecordHandlerDirectorNET director = new UserLogRecordHandlerDirectorNET(handler);
        int id = RRObjectHeap.AddObject(director);
        _SetHandler(director, id);
    }
}

public class RRObjectHeap
{

    class RRObjectHeap_support : RRNativeObjectHeapSupport
    {
        public override void DeleteObject_i(int id)
        {
            RRObjectHeap.DeleteObject(id);
        }
    }

    static RRObjectHeap_support support;

    static RRObjectHeap()
    {
        support = new RRObjectHeap_support();
        RRNativeObjectHeapSupport.Set_Support(support);
        // The native node is a static object destroyed by the C runtime after the managed runtime has shut
        // down. Directors it still holds (for example the exception handler) call DeleteObject_i when they are
        // released; without this, a program that exits without RobotRaconteurNode.s.Shutdown() crashes in
        // that call (as Shutdown() does, drop the support first)
        AppDomain.CurrentDomain.ProcessExit += (sender, e) => RRNativeObjectHeapSupport.Set_Support(null);
    }

    public static Dictionary<int, object> objects = new Dictionary<int, object>();
    public static int objectcount = 0;

    public static int AddObject(object o)
    {
        lock (objects)
        {
            if (objectcount > int.MaxValue - 10)
                objectcount = 0;
            objectcount++;
            while (objects.ContainsKey(objectcount))
                objectcount++;

            int i = objectcount;
            objects.Add(i, o);
            return i;
        }
    }

    public static void DeleteObject(int id)
    {
        lock (objects)
        {
            try
            {
                objects.Remove(id);
            }
            catch
            {}
        }
    }

    public static object GetObject(int id)
    {
        lock (objects)
        {
            try
            {
                return objects[id];
            }
            catch (KeyNotFoundException)
            {
                throw new ApplicationException("Internal stub error");
            }
        }
    }
}

public static class TaskFromResult
{
    public static Task<T> FromResult<T>(T value)
    {
#if !NET45_OR_GREATER
        var tcs = new TaskCompletionSource<T>();
        tcs.SetResult(value);
        return tcs.Task;
#else
        return Task.FromResult(value);
#endif
    }

    public static Task Delay(double milliseconds)
    {
#if !NET45_OR_GREATER
        var tcs = new TaskCompletionSource<bool>();
        System.Timers.Timer timer = new System.Timers.Timer();
        timer.Elapsed += (obj, args) =>
        { tcs.TrySetResult(true); };
        timer.Interval = milliseconds;
        timer.AutoReset = false;
        timer.Start();
        return tcs.Task;
#else
        return Task.Delay((int)milliseconds);
#endif
    }
};

}
