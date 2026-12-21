Constants and Enums
===================

Service definitions can define constants and enums. :py:meth:`RobotRaconteur.GetConstants` returns them as a MATLAB
struct. The first argument is a connected client object, and the second is the name of a service definition pulled by
the client.

* Constants and enums defined at the service definition level are fields of the returned struct.
* Constants defined inside an object or structure are in a nested struct named after the object or structure.
* Each enum is a struct with one field for each enum value. The values are ``int32``.

Enum values are passed to services as ``int32``.

.. code-block:: matlab

    c = RobotRaconteur.ConnectService('rr+tcp://localhost:52511?service=robot');

    robot_const = RobotRaconteur.GetConstants(c, 'com.robotraconteur.robotics.robot');
    halt_mode = robot_const.RobotCommandMode.halt;
    jog_mode = robot_const.RobotCommandMode.jog;

    c.command_mode = halt_mode;
    c.command_mode = jog_mode;

Use :py:meth:`RobotRaconteur.GetPulledServiceTypes` to list the service definitions pulled by the client. See the
Getting Started guide page
`Constants <https://robotraconteur.github.io/robotraconteur/doc/core/latest/getting_started/Constants.html>`_ for
more information.
