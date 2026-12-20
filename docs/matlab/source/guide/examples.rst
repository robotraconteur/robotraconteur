Examples
========

The Robot Raconteur repository contains MATLAB clients for several of the examples. Each example has a service in
another language, usually Python. See the ``README.md`` in each example directory for instructions to start the
service.

* `Reynard the Robot <https://github.com/robotraconteur/robotraconteur/tree/master/examples/reynard_the_robot/matlab>`_ -
  a cartoon robot with properties, functions, events, and wires
* `iRobot Create <https://github.com/robotraconteur/robotraconteur/tree/master/examples/irobot_create/matlab>`_ -
  events, callbacks, and wires
* `Simple Webcam <https://github.com/robotraconteur/robotraconteur/tree/master/examples/simple_webcam/matlab>`_ -
  objrefs, pipes, and memories
* `Standard Devices <https://github.com/robotraconteur/robotraconteur/tree/master/examples/standard_devices>`_ -
  clients for standard robots and cameras
* `Features <https://github.com/robotraconteur/robotraconteur/tree/master/examples/features>`_ - examples of
  individual features, including value types, subscriptions, authentication, and exceptions

More examples are in the
`Robot Raconteur MATLAB Examples <https://github.com/robotraconteur/RobotRaconteur_MATLAB_Examples>`_ repository.

Reynard the Robot Client
------------------------

.. literalinclude:: ../../../../examples/reynard_the_robot/matlab/client/reynard_robotraconteur_client.m
    :language: matlab

iRobot Create Client
--------------------

.. literalinclude:: ../../../../examples/irobot_create/matlab/client/irobot_create_client.m
    :language: matlab

Simple Webcam Client
--------------------

.. literalinclude:: ../../../../examples/simple_webcam/matlab/client/simple_webcam_client.m
    :language: matlab

Standard Robot Client
---------------------

.. literalinclude:: ../../../../examples/standard_devices/robot/matlab/robot_client_jog_freespace.m
    :language: matlab
