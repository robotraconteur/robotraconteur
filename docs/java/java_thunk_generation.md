# Java Thunk Source Generation

Robot Raconteur uses service definitions (`*.robdef` files) to define object types, value types, exceptions,
constants, and enums. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html).
Dynamic languages like Python handle these types at runtime. Java is statically typed, so Java source code
("thunk source") must be generated from the service definitions and compiled with the program. The
`RobotRaconteurGen` utility generates the thunk source. It can be run directly, or from CMake with the
`ROBOTRACONTEUR_GENERATE_THUNK` function.

## Running `RobotRaconteurGen`

```
RobotRaconteurGen --thunksource --lang=java [options] service1.robdef [service2.robdef ...]
```

| Option | Description |
| ---    | ---         |
| `--lang=java` | Generate Java source. Required. |
| `--output-dir=<dir>` | Directory for the generated files. Default is the current directory. The directory must exist. |
| `--import=<file>` | Load a service definition that is imported by the input files, without generating code for it. May be repeated. |
| `--include-path=<dir>` or `-I <dir>` | Add a directory to search for `*.robdef` files. May be repeated. |
| `--auto-import` | Automatically load imported service definitions found in the current directory and the include path. |

The `ROBOTRACONTEUR_ROBDEF_PATH` environment variable can also list search directories, separated by `;` on Windows
and `:` on other operating systems. The `--master-header` and `--outfile` options do not apply to Java. See the
[RobotRaconteurGen Utility](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/robotraconteurgen.html)
page for the other commands of the utility, such as `--md5passwordhash` and `--pullservicedef`.

Every imported service definition must be available when generating. Code for an imported service definition must
also be generated (in the same run or a separate run) and compiled into the program, unless it comes from another
library.

Example, used by the simple webcam example:

```
RobotRaconteurGen --thunksource --lang=java ../../robdef/experimental.simplewebcam3.robdef
```

## Generated Files

The Java package name is the service definition name. For a service definition named `experimental.create3`, the
files are written to `<output-dir>/experimental/create3/` and are in package `experimental.create3`. The prefix
used in some class names is the service definition name with each `.` replaced by `__`, for example
`experimental__create3`.

The following files are generated:

| File | Contents |
| ---  | ---      |
| `<prefix>Factory.java` | The service factory, for example `experimental__create3Factory`. It extends `ServiceFactory` and holds the service definition text and the packing code. Register it with `RobotRaconteurNode.s().registerServiceType(new experimental__create3Factory())`. |
| `<Object>.java` | A Java interface for each `object`, with a method for each member. Clients use it to call the service. Services implement it. |
| `async_<Object>.java` | A Java interface with asynchronous versions of the property, function, and objref members. Client object references implement it. |
| `<Object>_default_impl.java` | A default implementation of each object interface. Services usually extend it. See [Services](java_service.html). |
| `<Object>_stub.java` | The client stub (proxy) that implements both `<Object>` and `async_<Object>`. Internal. |
| `<Object>_skel.java` | The service skeleton that dispatches requests to the service object. Internal. |
| `<Struct>.java` | A class for each `struct`, implementing [RRStructure](../RRStructure.html), with a public field for each `field`. |
| `<Pod>.java` | A class for each `pod`, implementing [RRPod](../RRPod.html). |
| `<NamedArray>.java` | A class for each `namedarray`, implementing [RRNamedArray](../RRNamedArray.html). |
| `<Struct>_stub.java`, `<Pod>_stub.java`, `<NamedArray>_stub.java` | Packing and unpacking code for the value types. Internal. |
| `<Enum>.java` | A Java `enum` for each `enum`. See [Constants and Enums](java_constants.html). |
| `<Exception>.java` | A class for each `exception`, extending [RobotRaconteurRemoteException](../RobotRaconteurRemoteException.html). |
| `<prefix>Constants.java` | A class holding the constants. See [Constants and Enums](java_constants.html). |

The `_stub` and `_skel` classes are used by the library and should not be used directly.

Names that are Java keywords (for example `class` or `default`), or that conflict with the Robot Raconteur unsigned
classes (`UnsignedByte`, `UnsignedShort`, `UnsignedInt`, `UnsignedLong`), have an underscore appended. For example
a member named `default` becomes `default_`. `RobotRaconteurGen` prints a warning when it renames something.

## Compiling the Generated Source

Compile the generated files together with the program, with `RobotRaconteur.jar` on the classpath:

```
javac -cp RobotRaconteur.jar *.java experimental/simplewebcam3/*.java
```

Then register the generated factory before connecting to a service or registering a service:

```java
RobotRaconteurNode.s().registerServiceType(new experimental.simplewebcam3.experimental__simplewebcam3Factory());
```

Register a factory for every service definition used by the program, including imported definitions.

## CMake `ROBOTRACONTEUR_GENERATE_THUNK` Function

CMake projects can call `RobotRaconteurGen` at build time with the `ROBOTRACONTEUR_GENERATE_THUNK` function. For
Java, only one output variable is given (there are no header files):

```
ROBOTRACONTEUR_GENERATE_THUNK(<SRCS>
    <ROBDEF_FILES>
    LANG java
    [AUTO_IMPORT]
    [OUTDIR <DIRECTORY>]
    [INCLUDE_DIRS <INCLUDE_DIR1> [<INCLUDE_DIR2> ...]]
    [IMPORTS <ROBDEF_IMPORT_FILE1> [<ROBDEF_IMPORT_FILE2> ...]]
    )
```

`SRCS`

Variable that receives the generated `<prefix>Factory.java` file for each service definition. This file is the
output that CMake tracks. The other generated files are written to the same package directory.

`ROBDEF_FILES`

The `*.robdef` files to generate code for. Each file is looked up as given, and then in `INCLUDE_DIRS` and the
current source directory.

`LANG`

Must be `java`. The default is `cpp`.

`AUTO_IMPORT`

Pass `--auto-import` to `RobotRaconteurGen`.

`OUTDIR`

The output directory. The default is `CMAKE_CURRENT_BINARY_DIR`. The package directories are created inside it.

`INCLUDE_DIRS`

Additional directories to search for `*.robdef` files.

`IMPORTS`

Service definitions that are imported by `ROBDEF_FILES` but should not have code generated.

The `MASTER_HEADER`, `MASTER_HEADER_FILENAME`, and `CPP_EXTRA_INCLUDE` arguments only apply to C++.

The test suite in the repository (`test/java/CMakeLists.txt`) uses the function like this:

```
robotraconteur_generate_thunk(
    RR_THUNK_SRCS
    com.robotraconteur.testing.TestService1.robdef
    com.robotraconteur.testing.TestService2.robdef
    LANG
    java
    INCLUDE_DIRS
    "${CMAKE_SOURCE_DIR}/test/robdef"
    OUTDIR
    "${CMAKE_CURRENT_BINARY_DIR}/test_src")

add_custom_target(my_java_gen DEPENDS ${RR_THUNK_SRCS})
```

The function adds a custom command, so a target must depend on the outputs for the generation to run. Java
compilation is then usually done with a custom `javac` command, or with CMake's `UseJava` module, that compiles
`${OUTDIR}/<package path>/*.java` together with the program source.
