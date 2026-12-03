# Java Examples

The Robot Raconteur repository contains Java versions of three examples, each with a client and one or more
services:

* `examples/simple_webcam/java` - a webcam service and clients (`property`, `function`, `pipe`, `objref`, and
  `memory` members, and structures)
* `examples/irobot_create/java` - an iRobot Create service and client (`property`, `function`, `event`, `callback`,
  and `wire` members, structures, and enums)
* `examples/reynard_the_robot/java` - a client and two services for Reynard the Robot, a simple cartoon robot
  (`property`, `function`, `wire`, and `event` members, and timers)

Each example directory has a `README.md` with build and run instructions. Clients written in any language can be
used with any of the services, and the other way around.

## Building and Running the Examples

The examples are built from the command line, as described in
[Introduction and Getting Started](java_introduction.html):

1. Extract the Robot Raconteur Java release zip (or copy the build output) to a directory, for example
   `C:\ws\robotraconteur_java` on Windows or `$HOME/robotraconteur_java` on Linux and macOS.
2. Generate the thunk source for the service definition of the example, for example:

   ```
   RobotRaconteurGen --thunksource --lang=java ../../robdef/experimental.simplewebcam3.robdef
   ```

3. Compile the example together with the generated code:

   ```
   javac -cp C:\ws\robotraconteur_java\RobotRaconteur.jar *.java experimental\simplewebcam3\*.java
   ```

4. Run it with the jar on the classpath and the native library directory on `java.library.path`:

   ```
   java -cp C:\ws\robotraconteur_java\RobotRaconteur.jar;. -Djava.library.path=C:\ws\robotraconteur_java SimpleWebcamClient
   ```

On Linux and macOS use `/` in paths and `:` to separate classpath entries. Some examples need extra jars, which are
listed in their README files: the webcam examples need the OpenCV Java library (`opencv.jar`), the iRobot Create
service uses jSerialComm for the serial port, and the Reynard HTTP REST service uses `gson.jar`.

All of the examples follow the same structure:

```java
ClientNodeSetup setup = new ClientNodeSetup();
try
{
    RobotRaconteurNode.s().registerServiceType(new experimental__simplewebcam3Factory());
    // ... use the node
}
finally
{
    setup.finalize();
}
```

## Simple Webcam

Service definition: `examples/simple_webcam/robdef/experimental.simplewebcam3.robdef`. It defines the structures
`WebcamImage` and `WebcamImage_size`, the object `Webcam` with a `capture_frame()` function, a `frame_stream`
`readonly` pipe, and `buffer` and `multidimbuffer` memories, and the object `WebcamHost` with an `int32` indexed
objref `webcams`.

### Services

`SimpleWebcamService` serves a single camera as service `webcam` on TCP port 22355
(`rr+tcp://localhost:22355?service=webcam`). `MultiSimpleWebcamService` serves two cameras through a `WebcamHost`
object as service `multiwebcam` (`rr+tcp://localhost:22355?service=multiwebcam`). Only one can run at a time, since
they use the same port.

`Webcam_impl` extends the generated `Webcam_default_impl` and implements
[IRRServiceObject](../IRRServiceObject.html):

* `capture_frame()` grabs an image with OpenCV and returns a `WebcamImage` structure. The pixel data is stored in the
  `uint8[]` field `data`, which is an [UnsignedBytes](../UnsignedBytes.html). The method is `synchronized`, since it
  can be called from several threads.
* `frame_stream` is a `readonly` pipe, so the default implementation creates a
  [PipeBroadcaster](../PipeBroadcaster.html) in `rrvar_frame_stream`. `rRInitServiceObject()` sets its maximum
  backlog to 3 with `setMaxBacklog(3)`. `start_streaming()` starts a thread that captures frames and sends them to
  all connected clients with `rrvar_frame_stream.sendPacket(frame)`.
* `get_buffer()` and `get_multidimbuffer()` return `new ArrayMemory<UnsignedBytes>(m_buffer)` and
  `new MultiDimArrayMemory<UnsignedBytes>(m_multidimbuffer)`. `capture_frame_to_buffer()` fills these buffers. The
  multidimensional buffer is a [MultiDimArray](../MultiDimArray.html) in column-major order.

`WebcamHost_impl` extends `WebcamHost_default_impl` and implements the indexed objref with
`get_webcams(int ind)`, which returns one of its `Webcam_impl` objects.

The `main()` methods create the service objects, create a `ServerNodeSetup`, register the service type, and
register the service:

```java
ServerNodeSetup setup = new ServerNodeSetup("experimental.simplewebcam3", 22355);
try
{
    RobotRaconteurNode.s().registerServiceType(new experimental__simplewebcam3Factory());
    RobotRaconteurNode.s().registerService("webcam", "experimental.simplewebcam3", webcam);

    System.out.println("Webcam server started press enter to quit");
    System.in.read();

    webcam.shutdown();
}
finally
{
    setup.finalize();
}
```

### Clients

* `SimpleWebcamClient` connects to the multi-camera service, specifying the object type
  `experimental.simplewebcam3.WebcamHost`, gets the two cameras with `c_host.get_webcams(0)` and
  `c_host.get_webcams(1)`, and calls `capture_frame()` on each.
* `SimpleWebcamClient_streaming` connects to the single-camera service, connects the pipe with
  `c1.get_frame_stream().connect(-1)`, and adds a listener with `addPacketReceivedListener()`. The listener reads
  all available packets with `available()` and `receivePacket()`. The client then calls `start_streaming()`.
* `SimpleWebcamClient_memory` calls `capture_frame_to_buffer()`, then reads the `buffer` memory with
  `get_buffer().read(0, data, 0, l)` and a 100x100 segment of the `multidimbuffer` memory with
  `get_multidimbuffer().read(...)`.

```java
Webcam c1 = (Webcam)RobotRaconteurNode.s().connectService(url, null, null, null,
                                                          "experimental.simplewebcam3.Webcam");

Pipe<WebcamImage>.PipeEndpoint p = c1.get_frame_stream().connect(-1);
p.addPacketReceivedListener(new new_frame());
c1.start_streaming();
```

See [Clients](java_client.html) and [Services](java_service.html) for more on these member types.

## iRobot Create

Service definition: `examples/irobot_create/robdef/experimental.create3.robdef`. It defines the enum
`CreateStateFlags`, the structure `CreateState`, and the object `Create` with functions such as `drive()`,
`readonly` properties, an event `bump`, a `readonly` wire `create_state`, and a callback `play_callback`.

### Service

`iRobotCreateService` takes the serial port name (default `/dev/ttyUSB0`) and serves the robot as service `create` on
TCP port 22354 (`rr+tcp://localhost:22354?service=create`). `Create_impl` extends `Create_default_impl`:

* Functions such as `drive()` send commands to the robot over the serial port, using `synchronized` blocks to
  protect the port.
* When a sensor packet arrives, the service sets the `create_state` wire value with
  `rrvar_create_state.setOutValue(state)`. `rrvar_create_state` is the [WireBroadcaster](../WireBroadcaster.html)
  created by the default implementation for the `readonly` wire.
* The `bump` event is fired by calling each listener in `rrvar_bump`:

  ```java
  for (Action a : rrvar_bump)
  {
      a.action();
  }
  ```

* `readonly` properties are updated by setting the `rrvar_` fields, for example `rrvar_distance_traveled`.
* `claim_play_callback()` stores the endpoint of the calling client with `ServerEndpoint.getCurrentEndpoint()`.
  When the play button is pressed, the service calls that client:

  ```java
  UnsignedBytes notes =
      get_play_callback().getClientFunction(play_client).func(rrvar_distance_traveled, rrvar_angle_traveled);
  ```

* The `create_state_flags` field is a `uint32`, so it is an [UnsignedInt](../UnsignedInt.html). It is built from the
  `CreateStateFlags` enum values with `getValue()`.

### Client

`iRobotCreateClient` connects to the service and:

* adds a `bump` event listener with `c.addbumpListener(new Bump())`, where `Bump` implements [Action](../Action.html)
* connects the `create_state` wire with `c.get_create_state().connect()` and adds a value listener with
  `addWireValueListener()`
* sets the callback function with `c.get_play_callback().setFunction(new play_callback())`, where `play_callback`
  implements `Func2<Double, Double, UnsignedBytes>`, and calls `claim_play_callback()`
* drives the robot with `c.drive(0.150, 5.0)`, waits, and stops

```java
Create c = (Create)RobotRaconteurNode.s().connectService(url, null, null, null, "experimental.create3.Create");
c.addbumpListener(new Bump());

Wire<CreateState>.WireConnection wire = c.get_create_state().connect();
wire.addWireValueListener(new wire_changed());

c.get_play_callback().setFunction(new play_callback());
c.claim_play_callback();

c.drive(0.150, 5.0);
```

## Reynard the Robot

Service definition: `examples/reynard_the_robot/robdef/experimental.reynard_the_robot.robdef`. It defines the
structure `ReynardState` and the object `Reynard`, with functions to teleport and drive the robot and its arm, a
`color` property, a `readonly` wire `state`, and an event `new_message`. Reynard is a simulated cartoon robot that
runs in a web browser. It is installed and started with Python (`python -m reynard_the_robot`); see the README files
for setup.

### Client

`reynard_robotraconteur_client` connects to `rr+tcp://localhost:29200?service=reynard` and:

* reads the state with a wire "peek": `c.get_state().peekInValue()`
* calls functions such as `c.teleport(0.1, -0.2)`, `c.drive_robot(0.5, -0.2, -1, false)`, and
  `c.setf_arm_position(...)`
* sets and reads the `color` property, a `double[]`, with `c.set_color(new double[] {1.0, 0.0, 0.0})` and
  `c.get_color()`
* waits with `RobotRaconteurNode.s().sleep(1000)`

### Services

Two services are provided, which control the robot through different communication interfaces:

* `service/http_rest` - communicates with Reynard using its HTTP REST API (`java.net.HttpURLConnection` and gson).
  This is typical of drivers for many industrial robots and devices.
* `service/ascii_socket` - communicates with Reynard using a simple text protocol over a TCP socket.

Both use TCP port 59201. `Reynard_impl` extends `Reynard_default_impl` and implements each function by sending a
request to the robot. Errors are reported to the client by throwing
[OperationFailedException](../OperationFailedException.html). The `state` wire is updated from a timer:

```java
_state_timer = RobotRaconteurNode.s().createTimer(250, cb);
_state_timer.start();
```

Every 250 ms the timer callback reads the robot state, fills a `ReynardState` structure, and calls
`rrvar_state.setOutValue(state)` on the [WireBroadcaster](../WireBroadcaster.html) created by the default
implementation. Errors in the timer callback are logged with
`RobotRaconteurNode.s().logMessage(LogLevel.LogLevel_Warning, ...)`. See
[Multithreading and Asynchronous Operations](java_threads_and_async.html) for more on timers.
