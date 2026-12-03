Discovery
=========

Robot Raconteur nodes announce themselves on the local network. Discovery uses these announcements to find services
and nodes without knowing their URLs. See the framework
`Nodes and Communication <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html>`_
page for how discovery works.

Subscriptions also use discovery, and are recommended for most applications. See :doc:`subscriptions`.

Detected Nodes
--------------

The node keeps a cache of the nodes detected on the network. When the toolbox is first loaded, the cache is empty.
Call :py:meth:`RobotRaconteur.UpdateDetectedNodes` to refresh the cache before using the discovery functions, or wait
about 10 seconds for the announcements to be received. :py:meth:`RobotRaconteur.GetDetectedNodes` returns the NodeIDs
of the nodes in the cache.

Service Discovery
-----------------

:py:meth:`RobotRaconteur.FindServiceByType` finds services with a root object that is, or implements, the specified
type. It returns a cell array of structs with the fields ``Name``, ``RootObjectType``, ``RootObjectImplements``,
``ConnectionURL``, ``Attributes``, ``NodeID``, and ``NodeName``. ``ConnectionURL`` is a cell array of URLs, and can
be passed directly to :py:meth:`RobotRaconteur.ConnectService`.

.. code-block:: matlab

    RobotRaconteur.UpdateDetectedNodes();

    services = RobotRaconteur.FindServiceByType('experimental.reynard_the_robot.Reynard');
    assert(length(services) > 0, 'No services detected');

    c = RobotRaconteur.ConnectService(services{1}.ConnectionURL);
    c.say('Hello from discovery!');
    RobotRaconteur.DisconnectService(c);

Node Discovery
--------------

:py:meth:`RobotRaconteur.FindNodeByID` and :py:meth:`RobotRaconteur.FindNodeByName` find nodes by NodeID or NodeName.
They return a cell array of structs with the fields ``NodeID``, ``NodeName``, and ``ConnectionURL``. These functions
are rarely needed. Use :py:meth:`RobotRaconteur.FindServiceByType` to find services.

.. code-block:: matlab

    nodes = RobotRaconteur.FindNodeByName('experimental.reynard_the_robot');
