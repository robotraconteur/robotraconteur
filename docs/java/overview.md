# Robot Raconteur Java Library

Robot Raconteur is an object-oriented, client-service communication framework for robotics and automation. The
Robot Raconteur Java library wraps the Robot Raconteur Core C++ library using SWIG and the Java Native Interface
(JNI). Java programs can create clients that connect to Robot Raconteur services written in any language, and can
implement services that clients written in any language can use. All of the public API is in the
`com.robotraconteur` package. Code generated from service definitions by `RobotRaconteurGen` goes into one package
for each service definition.

New users should read the Framework pages listed below first, then the
[Java Introduction](com/robotraconteur/doc-files/java_introduction.html).

## Java Guide

* [Introduction and Getting Started](com/robotraconteur/doc-files/java_introduction.html) - installation,
  building from source, classpath and native library setup, a minimal client and service
* [Thunk Source Generation](com/robotraconteur/doc-files/java_thunk_generation.html) - using `RobotRaconteurGen`
  and CMake to generate Java code from service definitions
* [Node Setup](com/robotraconteur/doc-files/java_node_setup.html) - `ClientNodeSetup`, `ServerNodeSetup`,
  and `SecureServerNodeSetup`
* [Value Types](com/robotraconteur/doc-files/java_value_types.html) - how service definition types map to Java
  types
* [Clients](com/robotraconteur/doc-files/java_client.html) - connecting to services and using every member type
* [Services](com/robotraconteur/doc-files/java_service.html) - implementing service objects, security, and locking
* [Multithreading and Asynchronous Operations](com/robotraconteur/doc-files/java_threads_and_async.html)
* [Subscriptions](com/robotraconteur/doc-files/java_subscriptions.html) - automatic client connection management
* [Discovery](com/robotraconteur/doc-files/java_discovery.html) - finding services and nodes
* [Constants and Enums](com/robotraconteur/doc-files/java_constants.html)
* [Examples](com/robotraconteur/doc-files/java_examples.html) - a walkthrough of the Java examples in the
  repository

## Key API Entry Points

* [RobotRaconteurNode](com/robotraconteur/RobotRaconteurNode.html) - the node singleton, accessed with
  `RobotRaconteurNode.s()`. It is used to register service types, connect to services, register services,
  create subscriptions, run discovery, and set timeouts.
* [ClientNodeSetup](com/robotraconteur/ClientNodeSetup.html),
  [ServerNodeSetup](com/robotraconteur/ServerNodeSetup.html), and
  [SecureServerNodeSetup](com/robotraconteur/SecureServerNodeSetup.html) - set up the node and its transports,
  and shut the node down again. All three extend
  [RobotRaconteurNodeSetup](com/robotraconteur/RobotRaconteurNodeSetup.html).
* [ServiceSubscription](com/robotraconteur/ServiceSubscription.html),
  [WireSubscription](com/robotraconteur/WireSubscription.html),
  [PipeSubscription](com/robotraconteur/PipeSubscription.html), and
  [ServiceInfo2Subscription](com/robotraconteur/ServiceInfo2Subscription.html) - subscriptions that manage
  client connections automatically
* [ServiceSubscriptionFilter](com/robotraconteur/ServiceSubscriptionFilter.html) - filter the services that a
  subscription connects to
* Member classes: [Pipe](com/robotraconteur/Pipe.html), [Wire](com/robotraconteur/Wire.html),
  [Callback](com/robotraconteur/Callback.html), [ArrayMemory](com/robotraconteur/ArrayMemory.html),
  [MultiDimArrayMemory](com/robotraconteur/MultiDimArrayMemory.html),
  [Generator1](com/robotraconteur/Generator1.html), [Generator2](com/robotraconteur/Generator2.html), and
  [Generator3](com/robotraconteur/Generator3.html)
* Service helpers: [WireBroadcaster](com/robotraconteur/WireBroadcaster.html),
  [WireUnicastReceiver](com/robotraconteur/WireUnicastReceiver.html),
  [PipeBroadcaster](com/robotraconteur/PipeBroadcaster.html),
  [IRRServiceObject](com/robotraconteur/IRRServiceObject.html), and
  [ServiceSecurityPolicy](com/robotraconteur/ServiceSecurityPolicy.html)
* Value types: [MultiDimArray](com/robotraconteur/MultiDimArray.html),
  [UnsignedInt](com/robotraconteur/UnsignedInt.html), [UnsignedBytes](com/robotraconteur/UnsignedBytes.html),
  [CDouble](com/robotraconteur/CDouble.html), and the other unsigned and complex number classes
* [RobotRaconteurException](com/robotraconteur/RobotRaconteurException.html) - base class of the Robot
  Raconteur exceptions

## Framework

These pages describe the Robot Raconteur framework, independent of programming language. They are shared with the
other language libraries.

* [Introduction](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html)
* [Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html)
* [Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html)
* [Exceptions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/exceptions.html)
* [Security](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html)
* [Object Locking](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/locking.html)
* [Ecosystem](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/ecosystem.html)

## Utility

* [Node Setup Command Line Options](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/command_line_options.html)
* [Logging](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/logging.html)
* [Taps](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/taps.html)
* [RobotRaconteurGen Utility](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/robotraconteurgen.html)
