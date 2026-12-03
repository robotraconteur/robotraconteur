RobotRaconteur
==============

.. py:class:: RobotRaconteur

   The ``RobotRaconteur`` class contains static functions to use the Robot Raconteur node. It is not instantiated.
   Call the functions using the class name, for example ``RobotRaconteur.ConnectService(url)``.

   Run ``help RobotRaconteur`` in MATLAB for an overview, or ``help RobotRaconteur.<name>`` for help on a function.

Clients
-------

.. py:method:: RobotRaconteur.ConnectService(url, username, credentials)
   :staticmethod:

   Connect to a service, and return the client object for the root object of the service.

   ``url`` is a Robot Raconteur URL, for example ``'rr+tcp://localhost:29200?service=reynard'``. It may also be a
   cell array of URLs, or a string with URLs separated by commas. All the URLs are tried, and the first successful
   connection is used.

   ``username`` is a string, and ``credentials`` is a ``containers.Map`` with string keys and
   :py:class:`RobotRaconteurVarValue` values. They are only needed for services that require authentication.

   The connection is closed by :py:meth:`RobotRaconteur.DisconnectService`, or when MATLAB exits.

   :return: A :py:class:`RobotRaconteurObject` client object

   .. code-block:: matlab

       c = RobotRaconteur.ConnectService('rr+tcp://localhost:29200?service=reynard');

       credentials = containers.Map({'password'}, {RobotRaconteurVarValue('my_password','string')});
       c = RobotRaconteur.ConnectService(url, 'my_username', credentials);

.. py:method:: RobotRaconteur.DisconnectService(obj)
   :staticmethod:

   Close a client connection created with :py:meth:`RobotRaconteur.ConnectService`. ``obj`` is the root client
   object.

.. py:method:: RobotRaconteur.EnableEvents(obj)
   :staticmethod:

   Enable events for the client object ``obj``. Events are ignored until they are enabled. Events are queued, and the
   listeners added with ``addlistener`` are called by :py:meth:`RobotRaconteur.ProcessRequests`.

.. py:method:: RobotRaconteur.DisableEvents(obj)
   :staticmethod:

   Disable events for the client object ``obj``.

.. py:method:: RobotRaconteur.ProcessRequests()
   :staticmethod:

   Run the pending events, callbacks, and asynchronous handlers. MATLAB is single threaded, so these only run when
   this function is called. Call it repeatedly while events, callbacks, or asynchronous operations are in use.

.. py:method:: RobotRaconteur.GetPulledServiceTypes(obj)
   :staticmethod:

   Get the names of the service definitions pulled by the client when it connected.

   :return: Cell array of strings

.. py:method:: RobotRaconteur.GetPulledServiceType(obj, name)
   :staticmethod:

   Get the text of the service definition ``name`` pulled by the client.

   :return: The service definition text

.. py:method:: RobotRaconteur.CreateStructure(obj, structure_type)
   :staticmethod:

   Create a structure of the fully qualified type ``structure_type``, with all fields set to default values. The
   structure type must be defined in a service definition pulled by the client ``obj``.

   :return: MATLAB struct

.. py:method:: RobotRaconteur.GetConstants(obj, service_type)
   :staticmethod:

   Get the constants and enums defined in the service definition ``service_type``, pulled by the client ``obj``.
   See :doc:`../guide/constants`.

   :return: MATLAB struct

Object Locking
--------------

.. py:method:: RobotRaconteur.RequestObjectLock(obj, type)
   :staticmethod:

   Request an exclusive lock on a service object and its sub objects. ``type`` is ``'User'`` or ``'Client'``, and
   defaults to ``'User'``. A ``'User'`` lock prevents other users from using the object. A ``'Client'`` lock
   prevents other client connections from using the object.

.. py:method:: RobotRaconteur.ReleaseObjectLock(obj)
   :staticmethod:

   Release a lock created with :py:meth:`RobotRaconteur.RequestObjectLock`. Locks are also released when the client
   connection is closed.

.. py:method:: RobotRaconteur.MonitorEnter(obj)
   :staticmethod:

   Create a monitor lock on a service object. Monitor locks are used for short operations that must not be
   interrupted by other clients.

.. py:method:: RobotRaconteur.MonitorExit(obj)
   :staticmethod:

   Release a monitor lock created with :py:meth:`RobotRaconteur.MonitorEnter`.

Subscriptions
-------------

.. py:method:: RobotRaconteur.SubscribeService(url, username, credentials)
   :staticmethod:

   Subscribe to a service using a URL. The subscription connects to the service, and connects again if the
   connection is lost. The arguments are the same as :py:meth:`RobotRaconteur.ConnectService`. ``username`` and
   ``credentials`` are optional.

   :return: :py:class:`RobotRaconteurServiceSubscription`

.. py:method:: RobotRaconteur.SubscribeServiceByType(service_types, filter)
   :staticmethod:

   Subscribe to all services with the specified root object types, found using discovery. ``service_types`` is a
   string or a cell array of strings. ``filter`` is an optional struct. See :doc:`../guide/subscriptions` for the
   filter fields.

   :return: :py:class:`RobotRaconteurServiceSubscription`

.. py:method:: RobotRaconteur.SubscribeServiceInfo2(service_types, filter)
   :staticmethod:

   Subscribe to information about the services with the specified root object types, found using discovery. The
   services are not connected. The arguments are the same as :py:meth:`RobotRaconteur.SubscribeServiceByType`.

   :return: :py:class:`RobotRaconteurServiceInfo2Subscription`

Discovery
---------

.. py:method:: RobotRaconteur.FindServiceByType(typename)
   :staticmethod:

   Find services with a root object that is, or implements, ``typename``.

   :return: Cell array of structs with the fields ``Name``, ``RootObjectType``, ``RootObjectImplements``,
            ``ConnectionURL``, ``Attributes``, ``NodeID``, and ``NodeName``

.. py:method:: RobotRaconteur.FindNodeByID(nodeid)
   :staticmethod:

   Find nodes with the NodeID ``nodeid``.

   :return: Cell array of structs with the fields ``NodeID``, ``NodeName``, and ``ConnectionURL``

.. py:method:: RobotRaconteur.FindNodeByName(name)
   :staticmethod:

   Find nodes with the NodeName ``name``.

   :return: Cell array of structs with the fields ``NodeID``, ``NodeName``, and ``ConnectionURL``

.. py:method:: RobotRaconteur.UpdateDetectedNodes()
   :staticmethod:

   Update the cache of detected nodes. Call before using discovery when the toolbox was just loaded.

.. py:method:: RobotRaconteur.GetDetectedNodes()
   :staticmethod:

   Get the NodeIDs of the nodes in the detected nodes cache.

   :return: Cell array of strings

Services
--------

See :doc:`../guide/service`.

.. py:method:: RobotRaconteur.StartLocalServer(nodename)
   :staticmethod:

   Start the local transport server, using ``nodename`` as the NodeName. The NodeID is loaded from local storage, or
   created if it does not exist. If the argument contains ``{``, it is used as the NodeID instead. Call before any
   other Robot Raconteur function in the MATLAB session.

.. py:method:: RobotRaconteur.StartLocalClient(nodename)
   :staticmethod:

   Start the local transport as a client, using ``nodename`` as the NodeName. If the argument contains ``{``, it is
   used to set the NodeID instead. Clients do not normally need this function.

.. py:method:: RobotRaconteur.StartTcpServer(port)
   :staticmethod:

   Start listening for TCP connections on ``port``. If ``port`` is 0, a free port is selected.

.. py:method:: RobotRaconteur.StartTcpServerUsingPortSharer()
   :staticmethod:

   Start the TCP server using the Robot Raconteur port sharer, which listens on port 48653 and forwards connections
   to nodes by NodeID and NodeName.

.. py:method:: RobotRaconteur.GetTcpListenPort()
   :staticmethod:

   :return: The TCP port the server is listening on, as ``int32``

.. py:method:: RobotRaconteur.IsTcpPortSharerRunning()
   :staticmethod:

   :return: ``true`` if the port sharer is running and connected

.. py:method:: RobotRaconteur.LoadTlsNodeCertificate()
   :staticmethod:

   Load the TLS certificate for the node from the system.

.. py:method:: RobotRaconteur.IsTlsNodeCertificateLoaded()
   :staticmethod:

   :return: ``true`` if a TLS certificate is loaded

.. py:method:: RobotRaconteur.RegisterServiceType(robdef_text)
   :staticmethod:

   Register a service definition, using the text of the definition.

.. py:method:: RobotRaconteur.GetRegisteredServiceTypes()
   :staticmethod:

   :return: Names of the registered service definitions

.. py:method:: RobotRaconteur.GetServiceType(servicename)
   :staticmethod:

   :return: The text of the registered service definition ``servicename``

.. py:method:: RobotRaconteur.RegisterService(name, type, obj, authdata)
   :staticmethod:

   Register the MATLAB object ``obj`` as a service named ``name``. ``type`` is the fully qualified object type.
   ``obj`` must be an instance of a ``classdef`` class that inherits from ``handle``, and may only have property,
   function, and event members. ``authdata`` is optional. If present, clients must authenticate, and ``authdata`` is
   a string in the ``PasswordFileUserAuthenticator`` format.

.. py:method:: RobotRaconteur.CloseService(name)
   :staticmethod:

   Close a service registered with :py:meth:`RobotRaconteur.RegisterService`.

.. py:method:: RobotRaconteur.ProcessServerRequests(timeout)
   :staticmethod:

   Wait up to ``timeout`` seconds for requests, and execute the pending requests for the registered services.
   ``timeout`` is limited to 10 seconds, and defaults to 10 seconds.

Timeouts
--------

.. py:method:: RobotRaconteur.getRequestTimeout()
   :staticmethod:

   :return: The request timeout in seconds. The default is 15 seconds.

.. py:method:: RobotRaconteur.setRequestTimeout(timeout)
   :staticmethod:

   Set the request timeout in seconds.

.. py:method:: RobotRaconteur.getTransportTimeout()
   :staticmethod:

   :return: The TCP transport receive timeout in seconds. The default is 15 seconds.

.. py:method:: RobotRaconteur.setTransportTimeout(timeout)
   :staticmethod:

   Set the TCP transport receive timeout in seconds. If no messages are received on a connection within this time,
   the connection is assumed to be lost.

Logging
-------

.. py:method:: RobotRaconteur.GetLogLevel()
   :staticmethod:

   :return: The log level: ``'DISABLE'``, ``'FATAL'``, ``'ERROR'``, ``'WARNING'``, ``'INFO'``, ``'DEBUG'``, or
            ``'TRACE'``

.. py:method:: RobotRaconteur.SetLogLevel(level)
   :staticmethod:

   Set the log level. The level is not case sensitive. The default is ``'WARNING'``.

.. py:method:: RobotRaconteur.OpenLogFile(filename)
   :staticmethod:

   Write log messages to the file ``filename`` instead of stderr.

.. py:method:: RobotRaconteur.CloseLogFile()
   :staticmethod:

   Close the log file opened with :py:meth:`RobotRaconteur.OpenLogFile`.

Time
----

.. py:method:: RobotRaconteur.nowUTC()
   :staticmethod:

   :return: The current time in UTC from the node clock, as a MATLAB serial date number

.. py:method:: RobotRaconteur.NowNodeTime()
   :staticmethod:

   :return: The current node time, as a MATLAB serial date number. The node time is synchronized with UTC when the
            node starts, and then increases steadily.

.. py:method:: RobotRaconteur.NodeSyncTimeUTC()
   :staticmethod:

   :return: The UTC time when the node clock was synchronized, as a MATLAB serial date number

.. py:method:: RobotRaconteur.Sleep(duration)
   :staticmethod:

   Sleep for ``duration`` seconds using the node clock. Use ``pause`` unless the node uses simulation time.

.. py:method:: RobotRaconteur.CreateRate(frequency)
   :staticmethod:

   Create a rate with ``frequency`` in Hz, used to keep a loop running at a fixed frequency.

   :return: :py:class:`RobotRaconteurRate`

Node
----

.. py:method:: RobotRaconteur.Shutdown()
   :staticmethod:

   Shut down the node and unload the mex file. The node is shut down automatically when MATLAB exits, so this is not
   normally needed.

Deprecated
----------

.. py:method:: RobotRaconteur.Connect(url, username, credentials)
   :staticmethod:

   Deprecated. Use :py:meth:`RobotRaconteur.ConnectService`.

.. py:method:: RobotRaconteur.Disconnect(obj)
   :staticmethod:

   Deprecated. Use :py:meth:`RobotRaconteur.DisconnectService`.

.. py:method:: RobotRaconteur.FindService(name)
   :staticmethod:

   Deprecated. Use :py:meth:`RobotRaconteur.FindServiceByType`.

.. py:method:: RobotRaconteur.clockUTC()
   :staticmethod:

   Deprecated. Use :py:meth:`RobotRaconteur.nowUTC`.
