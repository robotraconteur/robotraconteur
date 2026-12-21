Value Type Classes
==================

See :doc:`../guide/value_types` for how Robot Raconteur value types map to MATLAB types.

RobotRaconteurVarValue
----------------------

.. py:class:: RobotRaconteurVarValue(data, datatype)

   A value together with its Robot Raconteur type. Used for ``varvalue`` values, and for the values of the
   credentials map passed to :py:meth:`RobotRaconteur.ConnectService`. ``varvalue`` values received from a service
   are also returned as ``RobotRaconteurVarValue``.

   .. code-block:: matlab

       v = RobotRaconteurVarValue([1.1; 2.2], 'double[]');

   .. py:attribute:: data

      The value.

   .. py:attribute:: datatype

      The Robot Raconteur type of the value as a string, in service definition format, for example ``'double[]'``,
      ``'string'``, or ``'experimental.value_types.MyStructure'``.

RobotRaconteurEventData
-----------------------

.. py:class:: RobotRaconteurEventData(parameters)

   Event data used to fire events with parameters from a MATLAB service object. ``parameters`` is a cell column
   vector with one entry for each event parameter. See :doc:`../guide/service`.

   .. code-block:: matlab

       notify(o, 'testevent2', RobotRaconteurEventData({int32(10); int32(i)}))

   .. py:attribute:: Parameters

      The event parameters.
