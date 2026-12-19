.. _modifiers:

Member Modifiers
================

Member modifiers change the way a member behaves. Modifiers are specified between square brackets following the member
definition. The members ``distance_traveled``, ``angle_traveled``, ``bumpers``, and ``create_state`` in
"experimental.create." all use the ``readonly`` modifier. This means that the client can get these
values but cannot set them. The available member modifiers are as follows:

readonly
   |
   | **Valid Members:** ``property``, ``pipe``, ``wire``, ``memory``

   Specifies a member as readonly. For a ``wire``, the default implementation is ``WireBroadcaster``. For a ``pipe``,
   the default implementation is ``PipeBroadcaster``. For ``property`` and ``memory`` the setters are either disabled or
   not declared.

writeonly
   |
   | **Valid Members:** ``property``, ``pipe``, ``wire``, ``memory``

   Specifies a member as write. For a ``wire``, the default implementation is ``WireUnicastReceiver``. There is no
   default implementation for ``pipe``. For ``property`` and ``memory`` the getters are either disabled or not declared.

unreliable
   |
   | **Valid Members:** ``pipe``

   Specifies that a pipe is unreliable, meaning that packets may be lost and and/or returned out of order. Note that the
   ``unreliable`` keyword cannot be used with a ``PipeBroadcaster`` with a ``backlog`` value set. The backlog flow
   control requires that all sent packets arrive at their destination.

perclient
   |
   | **Valid Members:** ``property``

   Specifies that the value of a property is unique to the client. Most properties belong to the service and are the
   same for all connected clients. This modifier should be used for settings that are unique to each client such as
   session keys.

   ``perclient`` is semantic: Robot Raconteur does not store the value per client. The service implements it, for
   example by keeping the value for each client session.

urgent
   |
   | **Valid Members:** ``property``, ``function``, ``event``, ``callback``

   Specifies that a member requires high priority delivery. This should be used for operations like aborting a motion.
   **Note that this does not qualify as a method to implement an e-stop.**

   ``urgent`` is semantic: it describes the member, and does not currently change how it is delivered.

nolock
   |
   | **Valid Members:** ``property``, ``function``, ``pipe``, ``wire``, ``memory``

   Specifies that the member can be used by other clients while the object is locked. This is useful for members such
   as status that other clients should still be able to read.

nolockread
   |
   | **Valid Members:** ``property``, ``memory``

   Specifies that the member can be read by other clients while the object is locked. Writes are still blocked by the
   lock.

actuates
   |
   | **Valid Members:** ``property``, ``function``, ``pipe``, ``wire``, ``memory``

   Specifies that using the member may cause the device, or equipment the device controls, to physically act: motion,
   gripping, switching an output, or applying energy. This includes members that start an operation that acts later,
   such as a trajectory generator or a setpoint wire. Members that stop physical action, such as ``halt``, are not
   ``actuates`` members. Applies to writing or calling the member, and should not be used with ``readonly``.

influences
   |
   | **Valid Members:** ``property``, ``function``, ``pipe``, ``wire``, ``memory``

   Specifies that using the member changes whether or how the device will physically act, without causing physical
   action itself. Examples include selecting a command mode, enabling drive power, resetting errors, and changing a
   speed limit or a payload model. Applies to writing or calling the member, and should not be used with
   ``readonly``.

``actuates`` and ``influences`` are semantic. They let clients, user interfaces, and AI tools find members that may
cause physical action, for example to ask an operator for confirmation first. An object that uses either modifier on
any member is classified, and should tag every member that actuates or influences: its untagged members are declared
not to cause or influence physical action. An object without either modifier is unclassified, and how clients treat it
is up to the client. **These modifiers are not safety functions, and must not be relied upon to provide safety.**
