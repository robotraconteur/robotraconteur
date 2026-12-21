# Java Library Introduction and Getting Started

The Robot Raconteur Java library lets Java programs create Robot Raconteur clients and services. It wraps the
Robot Raconteur Core C++ library using SWIG and the Java Native Interface (JNI). The library has two parts:

* `RobotRaconteur.jar`, which contains the `com.robotraconteur` package
* a native shared library, `RobotRaconteurJavaNative-<platform>`, which contains the Core library and the JNI glue

Both parts must come from the same build. The jar loads the native library automatically when the first Robot
Raconteur class is used.

Read the framework
[Introduction](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html) and
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html)
pages before this guide. They explain nodes, services, object types, members, and value types.

Java is a statically typed language, so the types in service definitions must be turned into Java source code
before the program is compiled. The `RobotRaconteurGen` utility does this. See
[Thunk Source Generation](java_thunk_generation.html).

The library is compiled for Java 8 bytecode, so Java 8 or newer is required. The examples in the repository are
tested with OpenJDK 11 or newer.

## Installation

### Release Package

Each Robot Raconteur release on GitHub includes a zip file named `RobotRaconteur-Java-<ver>-Java.zip`. It contains
`RobotRaconteur.jar` and the native libraries for the supported platforms. Download it from the
[releases page](https://github.com/robotraconteur/robotraconteur/releases) and extract it to a directory, for
example `C:\ws\robotraconteur_java` on Windows or `$HOME/robotraconteur_java` on Linux and macOS.

On Ubuntu and Debian Linux, the apt packages do not include Java, so the library must be built from source. See the
[installation instructions](https://github.com/robotraconteur/robotraconteur/blob/master/docs/common/installation.md)
for the current list of packages for each platform.

### Building from Source

The Java library is built from the main Robot Raconteur repository using CMake. A Java Development Kit (JDK) and
SWIG 4.0.2 or newer must be installed in addition to the normal build dependencies. See the
[building instructions](https://github.com/robotraconteur/robotraconteur/blob/master/docs/common/building.md) for
the dependencies on each platform.

Enable the Java build with the `BUILD_JAVA` option. `BUILD_GEN` builds `RobotRaconteurGen`, which is needed to
generate thunk source:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_GEN=ON -DBUILD_JAVA=ON
cmake --build build --config Release
```

The jar and the native library are written to the same directory: `build/out/Java` for Release builds, or
`build/out_debug/Java` for Debug builds.

### Native Library Names

The native library name depends on the operating system and the processor:

| Platform | Library name used by `System.loadLibrary()` | File name |
| ---      | ---                                          | ---       |
| Windows x64 | `RobotRaconteurJavaNative-win64` | `RobotRaconteurJavaNative-win64.dll` |
| Windows x86 | `RobotRaconteurJavaNative-win32` | `RobotRaconteurJavaNative-win32.dll` |
| Linux x86_64 | `RobotRaconteurJavaNative-linux64` | `libRobotRaconteurJavaNative-linux64.so` |
| Linux x86 | `RobotRaconteurJavaNative-linux32` | `libRobotRaconteurJavaNative-linux32.so` |
| Linux arm64 (aarch64) | `RobotRaconteurJavaNative-linux-arm64` | `libRobotRaconteurJavaNative-linux-arm64.so` |
| Linux armhf (32-bit ARM) | `RobotRaconteurJavaNative-linux-armhf` | `libRobotRaconteurJavaNative-linux-armhf.so` |
| macOS | `RobotRaconteurJavaNative-darwin` | `libRobotRaconteurJavaNative-darwin.jnilib` |
| Android | `RobotRaconteurJavaNative-android` | `libRobotRaconteurJavaNative-android.so` |

On 32-bit ARM Linux the loader first tries `RobotRaconteurJavaNative-linux-arm`, and then
`RobotRaconteurJavaNative-linux-armhf`. If the native library cannot be found, an `UnsatisfiedLinkError` is thrown
when Robot Raconteur is first used.

### Classpath and `java.library.path`

`RobotRaconteur.jar` must be on the classpath when compiling and running. The directory containing the native
library must be on the Java library path, which is set with the `-Djava.library.path` option. The generated thunk
source is compiled along with the program.

On Windows (classpath entries separated by `;`):

```
javac -cp C:\ws\robotraconteur_java\RobotRaconteur.jar *.java experimental\service_example1\*.java
java -cp C:\ws\robotraconteur_java\RobotRaconteur.jar;. -Djava.library.path=C:\ws\robotraconteur_java MyClient
```

On Linux and macOS (classpath entries separated by `:`):

```
javac -cp $HOME/robotraconteur_java/RobotRaconteur.jar *.java experimental/service_example1/*.java
java -cp $HOME/robotraconteur_java/RobotRaconteur.jar:. -Djava.library.path=$HOME/robotraconteur_java MyClient
```

## A Minimal Client and Service

The following service definition is used in this example. Save it as `experimental.service_example1.robdef`:

```
service experimental.service_example1

stdver 0.10

object MyObject
    property double my_property
    function void my_function()
end
```

Generate the Java thunk source in the current directory:

```
RobotRaconteurGen --thunksource --lang=java experimental.service_example1.robdef
```

This creates the package directory `experimental/service_example1` containing the interface `MyObject`, the
default implementation `MyObject_default_impl`, the service factory `experimental__service_example1Factory`, and
supporting classes.

### Service

The service implements `MyObject` by extending the generated default implementation, registers the service type,
and registers the object as a service:

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class MyService
{
    static class MyObjectImpl extends MyObject_default_impl
    {
        @Override public synchronized void my_function()
        {
            System.out.println("my_property is currently: " + rrvar_my_property);
        }
    }

    public static void main(String[] args) throws Exception
    {
        // Set up the node as a server listening on TCP port 62222
        ServerNodeSetup setup = new ServerNodeSetup("experimental.service_example1", 62222, args);
        try
        {
            RobotRaconteurNode.s().registerServiceType(new experimental__service_example1Factory());

            MyObjectImpl obj = new MyObjectImpl();
            RobotRaconteurNode.s().registerService("my_service", "experimental.service_example1", obj);

            System.out.println("Service started, press enter to quit");
            System.in.read();
        }
        finally
        {
            // Shut down the node
            setup.finalize();
        }
    }
}
```

### Client

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class MyClient
{
    public static void main(String[] args)
    {
        ClientNodeSetup setup = new ClientNodeSetup(args);
        try
        {
            RobotRaconteurNode.s().registerServiceType(new experimental__service_example1Factory());

            MyObject c = (MyObject)RobotRaconteurNode.s().connectService(
                "rr+tcp://localhost:62222?service=my_service");

            c.set_my_property(1.234);
            System.out.println("my_property: " + c.get_my_property());
            c.my_function();
        }
        finally
        {
            setup.finalize();
        }
    }
}
```

Start the service first, then run the client in a second terminal.

## Java Notes

* `RobotRaconteurNode.s()` returns the single node instance for the process. See
  [RobotRaconteurNode](../RobotRaconteurNode.html).
* The node setup classes do not implement `AutoCloseable`. Call `finalize()` on the node setup object in a
  `finally` block to shut down the node. See [Node Setup](java_node_setup.html).
* Robot Raconteur methods use the normal Java naming convention, with the first letter lowercase. For example the
  C++ `RobotRaconteurNode::ConnectService()` is `connectService()` in Java.
* Callbacks and handlers use the `Action`, `Action1` ... `Action16` and `Func`, `Func1` ... `Func16` interfaces.
  Each has a single method, so Java 8 lambda expressions can be used. See
  [Multithreading and Asynchronous Operations](java_threads_and_async.html).
* Robot Raconteur exceptions extend [RobotRaconteurException](../RobotRaconteurException.html), which extends
  `RuntimeException`. Three error types use standard Java exceptions instead: `InvalidOperation` maps to
  `IllegalStateException`, `InvalidArgument` maps to `IllegalArgumentException`, and `NullValue` maps to
  `NullPointerException`.

## Next Steps

* [Thunk Source Generation](java_thunk_generation.html)
* [Node Setup](java_node_setup.html)
* [Value Types](java_value_types.html)
* [Clients](java_client.html)
* [Services](java_service.html)
* [Examples](java_examples.html)
