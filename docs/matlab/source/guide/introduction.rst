Introduction and Getting Started
================================

The Robot Raconteur MATLAB toolbox is an implementation of Robot Raconteur for MATLAB. It is a mex file,
``RobotRaconteurMex``, that contains the Robot Raconteur Core C++ library, and a set of MATLAB classes and functions
that call it. All functions are accessed through the :py:class:`RobotRaconteur` class, for example
:py:meth:`RobotRaconteur.ConnectService`.

Read the framework
`Introduction <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html>`_ and
`Service Definitions <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html>`_
pages before this guide. They explain nodes, services, object types, members, and value types.

MATLAB is normally used as a Robot Raconteur client. Clients "pull" the service definitions from the service when
they connect, and create the client objects dynamically. Unlike C++, C#, and Java, no thunk source needs to be
generated, and no service types need to be registered before connecting. There is also limited support for writing
simple services in MATLAB. See :doc:`service`.

Installation
------------

Add-On Manager
^^^^^^^^^^^^^^

The preferred way to install the toolbox is the MATLAB Add-On Manager. Click **Add-Ons**, search for
"Robot Raconteur", select **Robot Raconteur Matlab**, and click **Add from GitHub**. The toolbox is installed and added to the
MATLAB path. The toolbox is also available from the
`MATLAB File Exchange <https://www.mathworks.com/matlabcentral/fileexchange/176028-robot-raconteur-matlab>`_.

Release Packages
^^^^^^^^^^^^^^^^

Each Robot Raconteur release on GitHub includes MATLAB packages for each supported platform, for example
``RobotRaconteur-<ver>-MATLAB-win64.zip`` or ``RobotRaconteur-<ver>-MATLAB-glnxa64.tar.gz``. Download the package
from the `releases page <https://github.com/robotraconteur/robotraconteur/releases>`_, extract it, and add the
extracted directory to the MATLAB path:

.. code-block:: matlab

    addpath('C:\ws\RobotRaconteur-MATLAB-win64')

Use ``savepath`` or the **Set Path** dialog to keep the directory on the path between MATLAB sessions.

Building from Source
^^^^^^^^^^^^^^^^^^^^

The MATLAB toolbox is built from the main Robot Raconteur repository using CMake. MATLAB must be installed in
addition to the normal build dependencies. See the
`building instructions <https://github.com/robotraconteur/robotraconteur/blob/master/docs/common/building.md>`_ for
the dependencies on each platform.

Enable the MATLAB build with the ``BUILD_MATLAB_MEX`` option. CMake uses ``FindMatlab`` to locate MATLAB. If more
than one MATLAB version is installed, set ``Matlab_ROOT_DIR`` to the one to use:

.. code-block:: shell

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_MATLAB_MEX=ON
    cmake --build build --config Release

The mex file and the ``.m`` files are written to ``build/out/Matlab`` for Release builds. Add this directory to the
MATLAB path.

A Minimal Client
----------------

The following example connects to the Reynard the Robot example service and calls the ``say`` function. See
`Reynard the Robot <https://github.com/robotraconteur/robotraconteur/tree/master/examples/reynard_the_robot>`_ for
instructions to start the service.

.. literalinclude:: ../../../../examples/features/connecting/matlab/connect_url.m
    :language: matlab

The client object ``c`` returned by :py:meth:`RobotRaconteur.ConnectService` is an "object reference", also called
a proxy. Members of the service object are accessed with "dot" notation. Use ``type(c)`` to get the Robot Raconteur
type of the object, and ``members(c)`` to print the object definition. See :doc:`client`.

MATLAB Notes
------------

* The Robot Raconteur node is started automatically the first time a Robot Raconteur function is called. There is no
  node setup step in MATLAB. The node is shut down when MATLAB exits.
* MATLAB is single threaded. Events, callbacks, and asynchronous handlers are only run when
  :py:meth:`RobotRaconteur.ProcessRequests` is called. See :doc:`async`.
* MATLAB numbers are ``double`` by default. Values passed to Robot Raconteur must have the type in the service
  definition, for example ``int32(10)``. Arrays are column vectors. See :doc:`value_types`.
* Robot Raconteur errors are thrown as normal MATLAB errors, and can be caught with ``try`` and ``catch``. MATLAB does
  not filter errors by type, so check ``e.message`` to tell errors apart. See the framework
  `Exceptions <https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/exceptions.html>`_ page.

  .. literalinclude:: ../../../../examples/features/exceptions/matlab/exceptions_example.m
      :language: matlab

* Help is available for every class and function inside MATLAB. Run ``help RobotRaconteur`` for an overview.
