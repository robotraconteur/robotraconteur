Robot Raconteur MATLAB Documentation
====================================

.. image:: ../../figures/logo-header.svg
   :width: 600

Robot Raconteur is an object-oriented, client-service communication framework for robotics and automation. The
Robot Raconteur MATLAB toolbox lets MATLAB connect to Robot Raconteur services written in any language. Clients read
the object types and data types from the service when they connect, so no code generation is needed. Upon
connection, the objects and data types are available for use immediately. MATLAB can also act as a simple service.

New users should read the
`Getting Started Guide <https://robotraconteur.github.io/robotraconteur/doc/core/latest/getting_started/>`_ and the
Framework pages listed below first, then the :doc:`guide/introduction`.

The same help text is available inside MATLAB. Run ``help RobotRaconteur`` to get started, or ``help`` followed by
any class or function name on these pages, for example ``help RobotRaconteur.ConnectService``.

.. toctree::
   :maxdepth: 2
   :caption: MATLAB Guide:

   guide/introduction
   guide/value_types
   guide/client
   guide/async
   guide/subscriptions
   guide/discovery
   guide/constants
   guide/service
   guide/utility
   guide/examples

.. toctree::
   :maxdepth: 2
   :caption: Framework:

   Introduction <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html>
   Service Definitions <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html>
   Robot Raconteur Nodes and Communication <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html>
   Exceptions <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/exceptions.html>
   Security <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html>
   Object Locking <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/locking.html>
   Ecosystem <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/ecosystem.html>

.. toctree::
   :maxdepth: 2
   :caption: Utility:

   Logging <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/logging.html>
   Taps <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/taps.html>

.. toctree::
   :maxdepth: 2
   :caption: API:

   api/RobotRaconteur
   api/RobotRaconteurObject
   api/Members
   api/Subscriptions
   api/ValueTypes
   api/Utility

.. toctree::
   :maxdepth: 1
   :caption: Other Documentation:

   Getting Started with Robot Raconteur <https://robotraconteur.github.io/robotraconteur/doc/core/latest/getting_started/>
   Robot Raconteur Python <https://robotraconteur.github.io/robotraconteur/doc/core/latest/python/>
   Robot Raconteur C++ <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/>
   Robot Raconteur C# <https://robotraconteur.github.io/robotraconteur/doc/core/latest/net/>
   Robot Raconteur Java <https://robotraconteur.github.io/robotraconteur/doc/core/latest/java/>
   Standard Service Definitions <https://github.com/robotraconteur/robotraconteur_standard_robdef>

Indices and tables
==================

* :ref:`genindex`
* :ref:`search`
