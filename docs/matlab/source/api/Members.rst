Member Classes
==============

These classes are returned when using generator functions, pipes, wires, and memories of a
:py:class:`RobotRaconteurObject`. Their members use "dot" notation.

RobotRaconteurGenerator
-----------------------

.. py:class:: RobotRaconteurGenerator

   Generator returned by generator functions. Generators are used to transfer values that are too large for one
   message, and for long running operations that return updates or need periodic input.

   .. py:method:: Next(param)

      Advance the generator. ``param`` is only passed if the generator takes a parameter. Throws an error containing
      ``StopIterationException`` when there are no more values.

      :return: The next value, if the generator returns values

   .. py:method:: TryNext(param)

      Advance the generator without throwing an error at the end.

      :return: A two element cell array. The first element is ``true`` if a value was returned, and ``false`` if
               there are no more values. The second element is the value.

   .. py:method:: Close()

      Close the generator. This is not an error condition.

   .. py:method:: Abort()

      Abort the generator. The operation associated with the generator is aborted as quickly as possible.

   .. py:method:: async_Next(param, handler, handler_param, timeout)

      Asynchronous version of :py:meth:`Next`. ``param`` is only passed if the generator takes a parameter.
      ``timeout`` is optional, in seconds. The handler is ``handler(handler_param, ret, error)``, or
      ``handler(handler_param, error)`` if the generator does not return values.

   .. py:method:: async_Close(handler, handler_param, timeout)

      Asynchronous version of :py:meth:`Close`. The handler is ``handler(handler_param, error)``.

   .. py:method:: async_Abort(handler, handler_param, timeout)

      Asynchronous version of :py:meth:`Abort`. The handler is ``handler(handler_param, error)``.

RobotRaconteurPipeEndpoint
--------------------------

.. py:class:: RobotRaconteurPipeEndpoint

   Pipe endpoint, returned by the ``Connect(index)`` function of a pipe member. Pipes send packets between the client
   and service endpoints. Pass ``-1`` as the index to let the service select it.

   .. py:attribute:: Available

      The number of packets in the receive queue. Read only.

   .. py:attribute:: IsUnreliable

      ``1`` if the pipe is unreliable, otherwise ``0``. Read only.

   .. py:attribute:: Direction

      The direction of the pipe: ``0`` both, ``1`` read only, ``2`` write only. Read only.

   .. py:method:: SendPacket(packet)

      Send a packet to the service.

   .. py:method:: ReceivePacket()

      Receive the next packet in the receive queue. Throws an error if the queue is empty.

   .. py:method:: PeekNextPacket()

      Same as :py:meth:`ReceivePacket`, but the packet is not removed from the queue.

   .. py:method:: ReceivePacketWait(timeout)

      Receive the next packet, waiting up to ``timeout`` seconds for a packet if the queue is empty. ``timeout`` is
      optional.

   .. py:method:: PeekNextPacketWait(timeout)

      Same as :py:meth:`ReceivePacketWait`, but the packet is not removed from the queue.

   .. py:method:: TryReceivePacketWait(timeout, peek)

      Try to receive a packet, waiting up to ``timeout`` seconds. If ``peek`` is true, the packet is not removed from
      the queue. Both arguments are optional.

      :return: A two element cell array with a success flag and the packet

   .. py:method:: Close()

      Close the pipe endpoint.

RobotRaconteurWireConnection
----------------------------

.. py:class:: RobotRaconteurWireConnection

   Wire connection, returned by the ``Connect()`` function of a wire member. Wires send the "most recent" value. Each
   wire connection has an ``InValue`` received from the service, and an ``OutValue`` sent to the service.

   .. py:attribute:: InValue

      The most recent value received from the service. Read only. Throws an error if no value has been received.

   .. py:attribute:: OutValue

      The value sent to the service. Set it to send a new value.

   .. py:attribute:: InValueValid

      ``true`` if there is a valid ``InValue``. Read only.

   .. py:attribute:: OutValueValid

      ``true`` if there is a valid ``OutValue``. Read only.

   .. py:attribute:: LastValueReceivedTime

      The time the last value was received, in the clock of the sender. Read only.

   .. py:attribute:: LastValueSentTime

      The time the last value was sent, in the local node clock. Read only.

   .. py:attribute:: InValueLifespan

      The lifespan of ``InValue`` in seconds. After this time the value expires.

   .. py:attribute:: OutValueLifespan

      The lifespan of ``OutValue`` in seconds.

   .. py:attribute:: Direction

      The direction of the wire: ``0`` both, ``1`` read only, ``2`` write only. Read only.

   .. py:method:: WaitInValueValid(timeout)

      Wait up to ``timeout`` seconds for ``InValue`` to become valid.

   .. py:method:: WaitOutValueValid(timeout)

      Wait up to ``timeout`` seconds for ``OutValue`` to become valid.

   .. py:method:: Close()

      Close the wire connection.

RobotRaconteurMemoryClient
--------------------------

.. py:class:: RobotRaconteurMemoryClient

   Memory client, returned when reading a memory member. The memory client works like a MATLAB array. Use indexing to
   read and write parts of the memory, and ``(:)`` to read or write the whole memory. The standard ``size``,
   ``length``, ``ndims``, and ``numel`` functions return the dimensions of the memory.

   .. code-block:: matlab

       buffer = c.buffer;
       n = numel(buffer);
       data = buffer(:);
       buffer(1:10) = new_data;  % new_data must have the element type of the memory
