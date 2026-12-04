ProcessRequests and Asynchronous Operations
===========================================

ProcessRequests
---------------

The Robot Raconteur Core library uses a thread pool to send and receive messages in the background. MATLAB is single
threaded, so MATLAB code cannot run on these background threads. Events, callbacks, and asynchronous handlers are
queued instead, and run on the MATLAB thread when :py:meth:`RobotRaconteur.ProcessRequests` is called. Call
:py:meth:`RobotRaconteur.ProcessRequests` repeatedly while these are in use:

.. code-block:: matlab

    for i=1:100
        % Run any pending events, callbacks, and asynchronous handlers
        RobotRaconteur.ProcessRequests();
        pause(0.1);
    end

Normal synchronous operations, like reading a property or calling a function, do not need
:py:meth:`RobotRaconteur.ProcessRequests`.

MATLAB services use :py:meth:`RobotRaconteur.ProcessServerRequests` instead. See :doc:`service`.

Asynchronous Operations
-----------------------

Normal operations block MATLAB until the result is returned from the service. Asynchronous operations return
immediately, and call a handler function when the operation is complete. Asynchronous operations are useful for
reading many devices at the same time, and for long running operations.

Property gets, property sets, and functions can be called asynchronously by adding a prefix to the member name. The
asynchronous version takes the normal arguments, followed by a handler function, a parameter that is passed to the
handler, and an optional timeout in seconds. If the timeout is omitted, the operation does not time out. The
handler is called by :py:meth:`RobotRaconteur.ProcessRequests` when the operation is complete.

In each handler, ``error`` is empty if the operation succeeded, or a string containing the error message if it
failed.

Property Get
^^^^^^^^^^^^

Add ``async_get_`` to the property name:

.. code-block:: matlab

    obj.async_get_propertyname(handler, param, timeout)

    function myhandler(param, value, error)
    end

Property Set
^^^^^^^^^^^^

Add ``async_set_`` to the property name:

.. code-block:: matlab

    obj.async_set_propertyname(value, handler, param, timeout)

    function myhandler(param, error)
    end

Functions
^^^^^^^^^

Add ``async_`` to the function name:

.. code-block:: matlab

    obj.async_functionname(<parameters>, handler, param, timeout)

    function myhandler(param, error)         % Functions that return void
    end
    function myhandler(param, ret, error)    % Functions that return a value
    end

Generators
^^^^^^^^^^

:py:class:`RobotRaconteurGenerator` provides ``async_Next``, ``async_Close``, and ``async_Abort``, using the same
handler conventions.

Example
^^^^^^^

The following example reads a sensor from several clients at the same time. ``c`` is a cell array of connected
clients:

.. code-block:: matlab

    function [res, err] = read_sensors(c, timeout)
        N = length(c);
        res = cell(N,1);
        err = cell(N,1);
        active_keys = [];

        for i=1:N
            c{i}.async_ReadSensor(@handler, i, timeout);
            active_keys = [active_keys; i];
        end

        while ~isempty(active_keys)
            RobotRaconteur.ProcessRequests();
        end

        function handler(key, value, err1)
            res{key} = value;
            err{key} = err1;
            active_keys(active_keys==key) = [];
        end
    end

Timeouts
--------

Synchronous requests time out after 15 seconds by default. Use :py:meth:`RobotRaconteur.setRequestTimeout` to
change the timeout. See :doc:`utility`.
