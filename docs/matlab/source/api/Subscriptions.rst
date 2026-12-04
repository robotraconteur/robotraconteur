Subscriptions
=============

Subscription classes are returned by :py:meth:`RobotRaconteur.SubscribeService`,
:py:meth:`RobotRaconteur.SubscribeServiceByType`, and :py:meth:`RobotRaconteur.SubscribeServiceInfo2`. Their members
use "dot" notation. See :doc:`../guide/subscriptions`.

RobotRaconteurServiceSubscription
---------------------------------

.. py:class:: RobotRaconteurServiceSubscription

   Subscription that connects to services automatically, and connects again if a connection is lost.

   .. py:method:: GetDefaultClient()

      Get the "default client", which is the first connected client. Throws an error if no client is connected. Do
      not keep the returned client object, since it changes if the subscription connects again.

      :return: :py:class:`RobotRaconteurObject`

   .. py:method:: GetDefaultClientWait(timeout)

      Same as :py:meth:`GetDefaultClient`, but waits up to ``timeout`` seconds for a client to connect. ``timeout``
      is optional.

      :return: :py:class:`RobotRaconteurObject`

   .. py:method:: GetConnectedClients()

      :return: ``containers.Map`` of the connected clients. The keys are strings in the form
               ``'<NodeID>,<ServiceName>'``.

   .. py:method:: ClaimClient(client)

      Claim a client. The lifecycle of a claimed client is no longer managed by the subscription.

   .. py:method:: ReleaseClient(client)

      Release a client claimed with :py:meth:`ClaimClient`.

   .. py:method:: GetClientConnectFailures()

      :return: Cell array of strings with the error messages of failed connection attempts

   .. py:method:: SubscribeWire(wire_name, service_path)

      Subscribe to a wire member. ``service_path`` is optional, and defaults to the root object.

      :return: :py:class:`RobotRaconteurWireSubscription`

   .. py:method:: SubscribePipe(pipe_name, service_path)

      Subscribe to a pipe member. ``service_path`` is optional, and defaults to the root object.

      :return: :py:class:`RobotRaconteurPipeSubscription`

   .. py:method:: SubscribeSubObject(service_path)

      Subscribe to a sub object of the default client. The first segment of ``service_path`` may be ``*`` to match
      any service name.

      :return: :py:class:`RobotRaconteurSubObjectSubscription`

   .. py:method:: Close()

      Close the subscription and all its client connections.

RobotRaconteurServiceInfo2Subscription
--------------------------------------

.. py:class:: RobotRaconteurServiceInfo2Subscription

   Subscription that tracks the services detected on the network, without connecting to them.

   .. py:method:: GetDetectedServiceInfo2()

      :return: ``containers.Map`` of the detected services. The keys are strings in the form
               ``'<NodeID>,<ServiceName>'``. The values are structs with the same fields as the services returned by
               :py:meth:`RobotRaconteur.FindServiceByType`.

   .. py:method:: Close()

      Close the subscription.

RobotRaconteurWireSubscription
------------------------------

.. py:class:: RobotRaconteurWireSubscription

   Subscription to a wire member of all connected services. ``InValue`` is the most recent value received from any
   of the services.

   .. py:attribute:: InValue

      The most recent value received. Read only.

   .. py:attribute:: InValueValid

      ``true`` if there is a valid ``InValue``. Read only.

   .. py:attribute:: InValueLifespan

      The lifespan of ``InValue`` in seconds. Setting a lifespan is recommended, so that the value expires if new
      values stop arriving.

   .. py:attribute:: IgnoreInValue

      Set to ``true`` to ignore received values.

   .. py:method:: WaitInValueValid(timeout)

      Wait up to ``timeout`` seconds for ``InValue`` to become valid.

   .. py:method:: SetOutValueAll(value)

      Set the ``OutValue`` of the wire on all connected services.

   .. py:method:: Close()

      Close the wire subscription.

RobotRaconteurPipeSubscription
------------------------------

.. py:class:: RobotRaconteurPipeSubscription

   Subscription to a pipe member of all connected services. The packets received from all the services are placed in
   one receive queue.

   .. py:attribute:: Available

      The number of packets in the receive queue. Read only.

   .. py:attribute:: IgnoreInValue

      Set to ``true`` to ignore received packets. Use it when the subscription is only used to send packets.

   .. py:method:: ReceivePacket()

      Receive the next packet. Throws an error if the queue is empty.

   .. py:method:: ReceivePacketWait(timeout)

      Receive the next packet, waiting up to ``timeout`` seconds if the queue is empty. ``timeout`` is optional.

   .. py:method:: SendPacketAll(packet)

      Send a packet to all connected services.

   .. py:method:: Close()

      Close the pipe subscription.

RobotRaconteurSubObjectSubscription
-----------------------------------

.. py:class:: RobotRaconteurSubObjectSubscription

   Subscription to a sub object of the default client of a :py:class:`RobotRaconteurServiceSubscription`.

   .. py:method:: GetDefaultClient()

      Get the sub object of the default client. Throws an error if no client is connected.

      :return: :py:class:`RobotRaconteurObject`

   .. py:method:: GetDefaultClientWait(timeout)

      Same as :py:meth:`GetDefaultClient`, but waits up to ``timeout`` seconds for a client to connect.

      :return: :py:class:`RobotRaconteurObject`

   .. py:method:: Close()

      Close the subscription.
