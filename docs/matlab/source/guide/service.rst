Services
========

MATLAB is normally used as a client, but it can also act as a simple service. MATLAB services have the following
limits:

* Service objects may only have ``property``, ``function``, and ``event`` members.
* MATLAB is single threaded, so requests are only executed when :py:meth:`RobotRaconteur.ProcessServerRequests` is
  called.
* Only one object type is served, and there are no sub objects.

Use another language, such as Python, for services that need other member types or better performance. The complete
example in this page is in
`test/matlab/RunMatlabTestServer.m <https://github.com/robotraconteur/robotraconteur/blob/master/test/matlab/RunMatlabTestServer.m>`_.

Starting the Server
-------------------

Start the local and TCP transport servers before any other Robot Raconteur functions are used in the MATLAB session.
:py:meth:`RobotRaconteur.StartLocalServer` sets the NodeName of the node, and loads or creates its NodeID.
:py:meth:`RobotRaconteur.StartTcpServer` starts listening on a TCP port:

.. literalinclude:: ../../../../test/matlab/RunMatlabTestServer.m
    :language: matlab
    :lines: 4-9

Registering the Service Type
----------------------------

Register the service definition with :py:meth:`RobotRaconteur.RegisterServiceType`. The argument is the text of the
service definition. Use ``fileread`` to read it from a ``.robdef`` file:

.. code-block:: matlab

    RobotRaconteur.RegisterServiceType(fileread('example.MatlabTestService.robdef'));

Service Objects
---------------

The service object is an instance of a ``classdef`` class that inherits from ``handle``. Properties of the object type
are class properties, functions are class methods, and events are class events. Values use the same types as clients.
See :doc:`value_types`.

.. literalinclude:: ../../../../test/matlab/@MatlabTestServiceClass/MatlabTestServiceClass.m
    :language: matlab
    :lines: 7-

Registering the Service
-----------------------

:py:meth:`RobotRaconteur.RegisterService` registers the object as a service. The arguments are the service name, the
fully qualified object type, and the object:

.. code-block:: matlab

    o = MatlabTestServiceClass();
    RobotRaconteur.RegisterService('MatlabTestService', 'example.MatlabTestService.MatlabTestObject', o);

Clients connect to the service using the URL ``rr+tcp://<host>:4343?service=MatlabTestService``.
:py:meth:`RobotRaconteur.CloseService` closes the service.

Processing Requests and Firing Events
-------------------------------------

Call :py:meth:`RobotRaconteur.ProcessServerRequests` in a loop to execute requests from clients. The argument is the
maximum time to wait for requests, in seconds. Fire events using ``notify``. Pass event parameters using
:py:class:`RobotRaconteurEventData`, with the parameters in a cell column vector:

.. literalinclude:: ../../../../test/matlab/RunMatlabTestServer.m
    :language: matlab
    :lines: 46-

Authentication
--------------

Pass a fourth argument to :py:meth:`RobotRaconteur.RegisterService` to require clients to authenticate. The argument
is a string in the format of a ``PasswordFileUserAuthenticator`` password file. Each line has a username, the MD5 hash
of the password, and a comma separated list of privileges:

.. code-block:: matlab

    authdata = sprintf(['myusername 34819d7beeabb9260a5c854bc85b3e44 objectlock\n' ...
        'superuser f1bc69265be1165f64296bcb7ca180d5 objectlock,objectlockoverride\n']);
    RobotRaconteur.RegisterService('MatlabTestService', 'example.MatlabTestService.MatlabTestObject', o, authdata);

See the framework `Security <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html>`_
page for more information.

TLS
---

:py:meth:`RobotRaconteur.LoadTlsNodeCertificate` loads a TLS certificate for the node, so that clients can connect
using the secure ``rrs+tcp`` transport. :py:meth:`RobotRaconteur.IsTlsNodeCertificateLoaded` checks if a certificate
is loaded.
