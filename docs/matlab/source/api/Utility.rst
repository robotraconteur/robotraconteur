Utility Classes
===============

RobotRaconteurRate
------------------

.. py:class:: RobotRaconteurRate

   Rate used to keep a loop running at a fixed frequency. Created with :py:meth:`RobotRaconteur.CreateRate`.

   .. py:method:: Sleep()

      Sleep until the current loop period ends.

RobotRaconteurEventListener
---------------------------

.. py:class:: RobotRaconteurEventListener

   Returned by :py:meth:`RobotRaconteurObject.addlistener`. Use ``delete`` to remove the event listener.

Help Topics
-----------

The following help topics are available in MATLAB using ``help``:

* ``RobotRaconteur`` - overview and the list of commonly used functions
* ``RobotRaconteurFramework`` - links to the framework documentation
* ``RobotRaconteurValueTypes`` - value type mapping. See :doc:`../guide/value_types`.
* ``RobotRaconteurAsyncOps`` - asynchronous operations. See :doc:`../guide/async`.
* ``RobotRaconteurObject`` - client objects and members. See :doc:`../guide/client`.
