RobotRaconteurObject
====================

.. py:class:: RobotRaconteurObject

   Client object reference, also called a proxy. Returned by :py:meth:`RobotRaconteur.ConnectService`, by objref
   members, and by subscriptions. Members of the service object are accessed using "dot" notation. See
   :doc:`../guide/client` for how each member type is used.

   .. list-table::
      :header-rows: 1
      :widths: 20 80

      * - Member type
        - MATLAB syntax
      * - property
        - ``v = obj.name`` and ``obj.name = v``
      * - function
        - ``ret = obj.name(args...)``. Generator functions return a :py:class:`RobotRaconteurGenerator`.
      * - event
        - ``addlistener(obj, 'name', @handler)``, after :py:meth:`RobotRaconteur.EnableEvents`
      * - objref
        - ``obj2 = obj.get_name()`` or ``obj2 = obj.get_name(index)``
      * - pipe
        - ``ep = obj.name.Connect(index)`` returns a :py:class:`RobotRaconteurPipeEndpoint`
      * - callback
        - ``obj.name = @function_handle``
      * - wire
        - ``wc = obj.name.Connect()`` returns a :py:class:`RobotRaconteurWireConnection`. ``obj.name.PeekInValue()``,
          ``obj.name.PeekOutValue()``, and ``obj.name.PokeOutValue(v)`` access the wire without connecting.
      * - memory
        - ``mem = obj.name`` returns a :py:class:`RobotRaconteurMemoryClient`

   Property gets, property sets, and functions also have asynchronous versions, named ``async_get_name``,
   ``async_set_name``, and ``async_name``. See :doc:`../guide/async`.

   The following helper functions use normal MATLAB function call syntax.

   .. py:method:: type(obj)

      :return: The Robot Raconteur type of the object, as a string

   .. py:method:: members(obj)

      :return: The definition of the object type, as a string

   .. py:method:: servicedef(obj)

      :return: The text of the service definition that contains the object type

   .. py:method:: addlistener(obj, eventname, callback)

      Add a listener function for the event member ``eventname``. Events must be enabled with
      :py:meth:`RobotRaconteur.EnableEvents`, and listeners are called by :py:meth:`RobotRaconteur.ProcessRequests`.

      :return: :py:class:`RobotRaconteurEventListener`. Use ``delete`` on it to remove the listener.

   .. py:method:: constants(obj, service_type)

      Same as :py:meth:`RobotRaconteur.GetConstants`. If ``service_type`` is omitted, the constants of the service
      definition that contains the object type are returned.

   .. py:method:: createstructure(obj, structure_type)

      Same as :py:meth:`RobotRaconteur.CreateStructure`.

   .. py:method:: getpulledservicetypes(obj)

      Same as :py:meth:`RobotRaconteur.GetPulledServiceTypes`.

   .. py:method:: getpulledservicetype(obj, name)

      Same as :py:meth:`RobotRaconteur.GetPulledServiceType`.

   .. py:method:: enableevents(obj)

      Same as :py:meth:`RobotRaconteur.EnableEvents`.

   .. py:method:: disableevents(obj)

      Same as :py:meth:`RobotRaconteur.DisableEvents`.
