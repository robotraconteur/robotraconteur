Logging, Timeouts, and Time
===========================

Logging
-------

Robot Raconteur logs messages with the levels ``'DISABLE'``, ``'FATAL'``, ``'ERROR'``, ``'WARNING'``, ``'INFO'``,
``'DEBUG'``, and ``'TRACE'``. The default level is ``'WARNING'``. Use :py:meth:`RobotRaconteur.SetLogLevel` to change
the level, and :py:meth:`RobotRaconteur.GetLogLevel` to read it.

Log messages are written to stderr by default. On Windows, or when MATLAB is not started from a terminal, these
messages are not visible. Use :py:meth:`RobotRaconteur.OpenLogFile` to write the log to a file instead, and
:py:meth:`RobotRaconteur.CloseLogFile` to close it:

.. code-block:: matlab

    RobotRaconteur.OpenLogFile('robotraconteur-log.txt');
    RobotRaconteur.SetLogLevel('DEBUG');

    % Run the operations to debug

    RobotRaconteur.CloseLogFile();

See the framework `Logging <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/logging.html>`_ page
and the Getting Started guide page
`Debugging <https://robotraconteur.github.io/robotraconteur/doc/core/latest/getting_started/Debugging.html>`_ for more
information.

Timeouts
--------

Requests, like property reads and function calls, time out after 15 seconds by default. Use
:py:meth:`RobotRaconteur.setRequestTimeout` and :py:meth:`RobotRaconteur.getRequestTimeout` to change and read the
timeout, in seconds. :py:meth:`RobotRaconteur.setTransportTimeout` and :py:meth:`RobotRaconteur.getTransportTimeout`
set the time after which a TCP connection with no messages received is assumed to be lost. Most applications do not
need to change these timeouts.

Time and Rates
--------------

:py:meth:`RobotRaconteur.nowUTC` returns the current time in UTC, and :py:meth:`RobotRaconteur.NowNodeTime` returns
the current node time, as MATLAB serial date numbers. The node time is synchronized with UTC when the node starts,
and then increases steadily. These functions normally use the system clock, but may use simulation time if the node
is configured to use it.

:py:meth:`RobotRaconteur.Sleep` sleeps for a duration in seconds using the node clock.
:py:meth:`RobotRaconteur.CreateRate` creates a :py:class:`RobotRaconteurRate`, which keeps a loop running at a fixed
frequency:

.. code-block:: matlab

    r = RobotRaconteur.CreateRate(10);  % 10 Hz
    for i=1:100
        % Do the work for this loop iteration
        r.Sleep();
    end

Use the normal MATLAB ``pause`` function when the node is not using simulation time.

Shutdown
--------

The node is shut down when MATLAB exits or the mex file is unloaded. :py:meth:`RobotRaconteur.Shutdown` shuts down the
node explicitly. It is not normally needed.
