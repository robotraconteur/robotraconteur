Clients
=======

MATLAB clients connect to services, and then use the members of the service objects. The client reads the service
definitions from the service when it connects, and creates the client objects dynamically. No code generation or
type registration is needed.

Creating Client Connections
---------------------------

:py:meth:`RobotRaconteur.ConnectService` connects to a service using a URL, and returns the client object for the
root object of the service:

.. literalinclude:: ../../../../examples/features/connecting/matlab/connect_url.m
    :language: matlab

The returned object is a :py:class:`RobotRaconteurObject`. It is an "object reference", also called a proxy. Calls
to its members are sent to the service.

Robot Raconteur URLs
^^^^^^^^^^^^^^^^^^^^

URLs specify the transport to use, the connection information for the transport, optional NodeID and NodeName
information, and the name of the service. For example, ``rr+tcp://localhost:29200?service=reynard`` connects with
TCP to port 29200 on the local computer, and uses the service named ``reynard``. See the framework
`Nodes and Communication <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html>`_
page for the full URL format. URLs can also be found automatically using :doc:`discovery`.

The URL may also be a cell array of URLs, or a string with URLs separated by commas. All the URLs are tried, and the
first successful connection is used. The ``ConnectionURL`` field returned by
:py:meth:`RobotRaconteur.FindServiceByType` is a cell array of URLs, and can be passed directly.

Authentication
^^^^^^^^^^^^^^

Services may require clients to authenticate. Pass a username and a credentials map to
:py:meth:`RobotRaconteur.ConnectService`. The credentials are a ``containers.Map`` with string keys and
:py:class:`RobotRaconteurVarValue` values. Services using the password authenticator expect the key ``password``:

.. literalinclude:: ../../../../examples/features/authentication/matlab/authentication_example.m
    :language: matlab

See the framework `Security <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html>`_
page for more information.

Object Type and Definition
^^^^^^^^^^^^^^^^^^^^^^^^^^

Several helper functions return information about a client object:

.. code-block:: matlab

    type(c)        % The Robot Raconteur type of the object
    members(c)     % The definition of the object type
    servicedef(c)  % The service definition that contains the object type

:py:meth:`RobotRaconteur.GetPulledServiceTypes` returns the names of all the service definitions pulled by the
client, and :py:meth:`RobotRaconteur.GetPulledServiceType` returns the text of one of them.

Disconnecting Clients
---------------------

Use :py:meth:`RobotRaconteur.DisconnectService` to close the connection when it is no longer needed. Client
connections are closed when MATLAB exits, but are not closed when the client object is cleared.

.. code-block:: matlab

    RobotRaconteur.DisconnectService(c);

Subscriptions
-------------

:py:meth:`RobotRaconteur.ConnectService` creates a single connection. If the connection is lost, an error is thrown
and the client must connect again. Subscriptions manage connections automatically, and reconnect if the connection
is lost. Subscriptions are recommended for most applications. See :doc:`subscriptions`.

Client Members
--------------

Members of the service object are accessed with "dot" notation, except for helper functions like ``type`` and
``addlistener``, which use normal MATLAB function call syntax. The examples in this section use the
`Reynard the Robot <https://github.com/robotraconteur/robotraconteur/tree/master/examples/reynard_the_robot>`_,
`iRobot Create <https://github.com/robotraconteur/robotraconteur/tree/master/examples/irobot_create>`_, and
`Simple Webcam <https://github.com/robotraconteur/robotraconteur/tree/master/examples/simple_webcam>`_ examples.

Property Members
^^^^^^^^^^^^^^^^

Properties are read and written like MATLAB properties. The value must have the type in the service definition.

.. code-block:: matlab

    % Read a property
    c_color = c.color;

    % Write a property
    c.color = [1,0,0]';

Function Members
^^^^^^^^^^^^^^^^

Functions are called like MATLAB functions. Arguments must have the types in the service definition. The return
value is returned normally, or nothing is returned if the function returns ``void``.

.. code-block:: matlab

    c.drive_robot(0.5,-0.2,-1,false);

Generator Functions
"""""""""""""""""""

Functions that use the ``{generator}`` container type return a :py:class:`RobotRaconteurGenerator`. Generators are
used to transfer large values that do not fit in one message, and for long running operations that return updates
or need periodic input. Call ``Next()`` to advance the generator. ``Next()`` throws an error with
``StopIterationException`` when there are no more values. ``TryNext()`` returns a two element cell array with a
success flag and the return value, and does not throw an error at the end. Call ``Close()`` to close the generator
normally, or ``Abort()`` to abort the operation.

.. code-block:: matlab

    gen = c.my_generator_function(int32(10));
    while true
        res = gen.TryNext();
        if ~res{1}
            break
        end
        disp(res{2});
    end

Event Members
^^^^^^^^^^^^^

Events are received by adding a listener function with ``addlistener``. Events are disabled by default. Call
:py:meth:`RobotRaconteur.EnableEvents` to start receiving events for a client object. The listener function must
have one argument for each event parameter. MATLAB is single threaded, so the listeners are only called when
:py:meth:`RobotRaconteur.ProcessRequests` is called. See :doc:`async`.

.. code-block:: matlab

    RobotRaconteur.EnableEvents(c);
    evt = addlistener(c, 'new_message', @new_message_callback);

    for i=1:10
        RobotRaconteur.ProcessRequests();
        pause(0.1);
    end

    function new_message_callback(msg)
        disp(['New message: ' msg]);
    end

``addlistener`` returns a ``RobotRaconteurEventListener``. Use ``delete`` on it to remove the listener. Use
:py:meth:`RobotRaconteur.DisableEvents` to stop receiving events. Only enable events if they are used and processed,
since the received events are queued until :py:meth:`RobotRaconteur.ProcessRequests` is called.

ObjRef Members
^^^^^^^^^^^^^^

ObjRef members return client objects for other objects in the service. They are accessed with a function named
``get_`` followed by the member name. If the objref is indexed, the index is the argument of the function.

.. code-block:: matlab

    c_host = RobotRaconteur.ConnectService('rr+tcp://localhost:22355?service=multiwebcam');
    c1 = c_host.get_webcams(0);

Pipe Members
^^^^^^^^^^^^

Pipes send reliable or unreliable packet streams. Connect a pipe endpoint with the ``Connect()`` function of the
pipe member. The argument is the endpoint index. Use ``-1`` to let the service select the index. The returned
:py:class:`RobotRaconteurPipeEndpoint` is used to send and receive packets:

.. literalinclude:: ../../../../examples/simple_webcam/matlab/client/simple_webcam_client_stream.m
    :language: matlab
    :lines: 1-33

Callback Members
^^^^^^^^^^^^^^^^

Callbacks are functions in the client that the service calls. Set the callback member to a function handle. The
function must have the arguments and return value in the service definition. MATLAB is single threaded, so callbacks
are only run when :py:meth:`RobotRaconteur.ProcessRequests` is called. A callback request from the service waits up
to 10 seconds to be processed, so call :py:meth:`RobotRaconteur.ProcessRequests` often while callbacks are
expected.

.. code-block:: matlab

    c.play_callback = @play_callback;

    for i=1:100
        RobotRaconteur.ProcessRequests();
        pause(.1);
    end

    function notes=play_callback(distance, angle)
        notes = uint8([69,16,60,16,69,16])';
    end

Wire Members
^^^^^^^^^^^^

Wires send the "most recent" value. Connect a wire with the ``Connect()`` function of the wire member. The returned
:py:class:`RobotRaconteurWireConnection` has an ``InValue`` with the most recent value received from the service,
and an ``OutValue`` that sends a value to the service when set:

.. code-block:: matlab

    state_wire = c.create_state.Connect();
    state = state_wire.InValue;
    state_wire.Close();

Reading ``InValue`` throws an error if no value has been received yet. Use ``WaitInValueValid(timeout)`` to wait for
the first value.

If only the current value is needed, "peek" and "poke" the wire without connecting:

.. code-block:: matlab

    state = c.state.PeekInValue();     % Read the current value from the service
    out = c.state.PeekOutValue();      % Read the current client OutValue from the service
    c.state.PokeOutValue(new_value);   % Set the client OutValue in the service

Memory Members
^^^^^^^^^^^^^^

Memories are random access arrays in the service. Reading a memory member returns a
:py:class:`RobotRaconteurMemoryClient`. Store it in a variable before use. The memory client supports the standard
``size``, ``length``, ``ndims``, and ``numel`` functions, and normal indexing to read and write parts of the memory.
Use ``(:)`` to read or write the whole memory.

.. literalinclude:: ../../../../examples/simple_webcam/matlab/client/simple_webcam_client_memory.m
    :language: matlab
    :lines: 1-29

Object Locking
--------------

Clients can lock service objects to get exclusive access. See the framework
`Object Locking <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/locking.html>`_ page.

:py:meth:`RobotRaconteur.RequestObjectLock` requests a lock. A ``'User'`` lock prevents other users from using the
object and its sub objects. A ``'Client'`` lock prevents other client connections, including other connections by
the same user. :py:meth:`RobotRaconteur.ReleaseObjectLock` releases the lock.

.. code-block:: matlab

    RobotRaconteur.RequestObjectLock(c, 'Client');
    c.drive(0.2, 1.0);
    RobotRaconteur.ReleaseObjectLock(c);

Monitor locks are used for short operations that must not be interrupted by other clients. Use
:py:meth:`RobotRaconteur.MonitorEnter` and :py:meth:`RobotRaconteur.MonitorExit`:

.. code-block:: matlab

    RobotRaconteur.MonitorEnter(c);
    a = c.distance_traveled;
    RobotRaconteur.MonitorExit(c);
