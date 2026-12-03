Subscriptions
=============

Subscriptions create and manage client connections automatically. If a connection is lost, the subscription
connects again. Subscriptions are recommended over :py:meth:`RobotRaconteur.ConnectService` for most applications.
See the Getting Started guide page
`Creating Connections <https://robotraconteur.github.io/robotraconteur/doc/core/latest/getting_started/CreatingConnections.html>`_
for an introduction.

Service Subscriptions
---------------------

:py:meth:`RobotRaconteur.SubscribeService` creates a subscription to a service with a URL. It takes the same
arguments as :py:meth:`RobotRaconteur.ConnectService`. Use ``GetDefaultClientWait(timeout)`` to get the client
object, waiting up to ``timeout`` seconds for the connection:

.. literalinclude:: ../../../../examples/features/subscriptions/matlab/subscribe_url.m
    :language: matlab

Do not keep the client object for a long time. If the subscription connects again, it creates a new client object.
Call ``GetDefaultClient()`` or ``GetDefaultClientWait()`` each time the client is needed.

The :py:class:`RobotRaconteurServiceSubscription` returned by the subscribe functions has these functions:

* ``GetDefaultClient()`` returns the "default client", which is the first connected client. An error is thrown if no
  client is connected.
* ``GetDefaultClientWait(timeout)`` waits for a client to be connected.
* ``GetConnectedClients()`` returns a ``containers.Map`` of the connected clients. The keys are strings in the form
  ``'<NodeID>,<ServiceName>'``.
* ``ClaimClient(client)`` and ``ReleaseClient(client)`` claim a client so that its lifecycle is no longer managed by
  the subscription, and release it again.
* ``GetClientConnectFailures()`` returns a cell array with the error messages of failed connection attempts. Use it
  to find out why a subscription is not connecting.
* ``SubscribeWire()``, ``SubscribePipe()``, and ``SubscribeSubObject()`` create member subscriptions. See below.
* ``Close()`` closes the subscription and all its client connections.

Service Type Subscriptions
--------------------------

:py:meth:`RobotRaconteur.SubscribeServiceByType` uses discovery to find services on the network with a specified root
object type, and connects to them. ``service_types`` is a string or a cell array of strings.

.. literalinclude:: ../../../../examples/features/subscriptions/matlab/subscribe_type.m
    :language: matlab

Subscription Filters
--------------------

Pass a filter struct as the second argument to :py:meth:`RobotRaconteur.SubscribeServiceByType` or
:py:meth:`RobotRaconteur.SubscribeServiceInfo2` to select which services are used. Fields that are not present match
any value. The supported fields are:

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Field
     - Description
   * - ``ServiceNames``
     - Cell array of allowed service names
   * - ``TransportSchemes``
     - Cell array of allowed transport schemes, for example ``{'rr+tcp'}``
   * - ``Nodes``
     - Cell array of structs with the optional fields ``NodeID``, ``NodeName``, ``Username``, and ``Credentials``.
       ``Username`` and ``Credentials`` are used to authenticate. Only use them together with ``NodeID``, so that
       credentials are not sent to the wrong node.
   * - ``Attributes``
     - ``containers.Map`` of service attribute names and the values to match
   * - ``AttributesMatchOperator``
     - How the attributes are combined: ``'and'``, ``'or'``, ``'nand'``, or ``'nor'``
   * - ``MaxConnections``
     - Maximum number of connections. ``-1`` means no limit.

The ``Predicate`` filter field used by other languages is not supported in MATLAB.

.. literalinclude:: ../../../../examples/features/subscriptions/matlab/subscribe_filter.m
    :language: matlab

Wire Subscriptions
------------------

``SubscribeWire(wire_name, service_path)`` returns a :py:class:`RobotRaconteurWireSubscription`. The wire
subscription connects the wire on every connected client, and ``InValue`` holds the most recent value received from
any of them. ``service_path`` is optional, and defaults to the root object.

.. code-block:: matlab

    sub = RobotRaconteur.SubscribeService('rr+tcp://localhost:29200?service=reynard');
    state_sub = sub.SubscribeWire('state');
    state_sub.InValueLifespan = 0.5;

    state_sub.WaitInValueValid(5);
    state = state_sub.InValue;

Set ``InValueLifespan`` so that the value expires if the subscription stops receiving new values.
``SetOutValueAll(value)`` sends a value to all connected services.

Pipe Subscriptions
------------------

``SubscribePipe(pipe_name, service_path)`` returns a :py:class:`RobotRaconteurPipeSubscription`. The pipe subscription
connects a pipe endpoint on every connected client, and collects the received packets in one queue.

.. code-block:: matlab

    frame_sub = sub.SubscribePipe('frame_stream');
    while frame_sub.Available > 0
        frame = frame_sub.ReceivePacket();
    end

``SendPacketAll(packet)`` sends a packet to all connected services. If the subscription is only used to send packets,
set ``IgnoreInValue`` to ``true`` so that received packets are not queued.

Sub Object Subscriptions
------------------------

``SubscribeSubObject(service_path)`` returns a :py:class:`RobotRaconteurSubObjectSubscription`, which returns the
object at ``service_path`` in the default client. The first segment of the service path may be ``*`` to match any
service name. For example, ``'*.sub_obj'`` uses the ``sub_obj`` objref of the root object.

.. code-block:: matlab

    sub_obj_sub = sub.SubscribeSubObject('*.sub_obj');
    sub_obj = sub_obj_sub.GetDefaultClientWait(5);

ServiceInfo2 Subscriptions
--------------------------

:py:meth:`RobotRaconteur.SubscribeServiceInfo2` finds services by type, but does not connect to them. Use it to list
the services available on the network. ``GetDetectedServiceInfo2()`` returns a ``containers.Map``. The keys are
strings in the form ``'<NodeID>,<ServiceName>'``, and the values are structs with the same fields as the services
returned by :py:meth:`RobotRaconteur.FindServiceByType`.

.. code-block:: matlab

    sub = RobotRaconteur.SubscribeServiceInfo2('experimental.reynard_the_robot.Reynard');
    pause(5);
    services = values(sub.GetDetectedServiceInfo2());
    for i=1:length(services)
        disp(services{i}.ConnectionURL);
    end
    sub.Close();
