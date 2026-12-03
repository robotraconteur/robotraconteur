# Java Node Setup

A Robot Raconteur node must be set up before it can create client connections or accept connections from clients.
Setting up a node involves these steps:

1. Configure logging and taps
2. Register service types (the generated service factories)
3. Create, configure, and register transports
4. Configure timeouts (optional)

When the program exits, the node must be shut down.

The helper class [RobotRaconteurNodeSetup](../RobotRaconteurNodeSetup.html) and its subclasses
[ClientNodeSetup](../ClientNodeSetup.html), [ServerNodeSetup](../ServerNodeSetup.html), and
[SecureServerNodeSetup](../SecureServerNodeSetup.html) do most of this work. They create and configure the
transports in the constructor, using flags from
[RobotRaconteurNodeSetupFlags](../RobotRaconteurNodeSetupFlags.html) and, optionally, command line options. See
[Node Setup Command Line Options](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/command_line_options.html)
for the options that are available.

Unlike the C++ library, the Java node setup classes do not take a list of service types. Register each generated
service factory with `RobotRaconteurNode.s().registerServiceType()` after the node setup object is created.

The node setup classes do not implement `AutoCloseable`, so they cannot be used in a try-with-resources statement.
Call `finalize()` in a `finally` block to shut down the node. (`finalize()` is public on these classes and is safe to
call more than once.) The examples in the repository all use this pattern.

## Client Node Setup

[ClientNodeSetup](../ClientNodeSetup.html) is used when the node only creates outgoing client connections. By
default it enables the TCP, Local, and Intra transports, and listens for node discovery announcements. The
`HardwareTransport` is disabled by default. It can be enabled with the `--robotraconteur-hardware-enable=true`
command line option.

```java
import com.robotraconteur.*;

public class MyClient
{
    public static void main(String[] args)
    {
        // Pass args so that the command line options are parsed
        ClientNodeSetup setup = new ClientNodeSetup(args);
        try
        {
            RobotRaconteurNode.s().registerServiceType(
                new experimental.service_example1.experimental__service_example1Factory());

            // Node is now ready to create connections
            Object c = RobotRaconteurNode.s().connectService("rr+tcp://localhost:62222?service=my_service");
        }
        catch (Exception e)
        {
            System.err.println("Error occurred in client: " + e.toString());
        }
        finally
        {
            // Shut down the node
            setup.finalize();
        }
    }
}
```

The `ClientNodeSetup()` constructor with no arguments uses the default flags and does not read command line
options. `ClientNodeSetup(String node_name)` and `ClientNodeSetup(String node_name, int flags)` set the node name
and the flags.

## Server Node Setup

[ServerNodeSetup](../ServerNodeSetup.html) and [SecureServerNodeSetup](../SecureServerNodeSetup.html) take a node
name and a TCP port. Server nodes accept incoming connections, announce themselves for discovery, and can also
create client connections. `SecureServerNodeSetup` also loads the node's TLS certificate and requires clients to
use TLS for network connections. See
[Security](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html).

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class MyService
{
    public static void main(String[] args)
    {
        // Initialize the service object
        MyObjectImpl obj = new MyObjectImpl();

        ServerNodeSetup setup = new ServerNodeSetup("experimental.my_node", 62222, args);
        try
        {
            RobotRaconteurNode.s().registerServiceType(new experimental__service_example1Factory());

            // Register the service to make it available to clients
            RobotRaconteurNode.s().registerService("my_service", "experimental.service_example1", obj);

            // A server node may also create client connections
            Object c = RobotRaconteurNode.s().connectService("rr+tcp://192.168.124.125:62222?service=my_service");

            System.out.println("Press enter to quit");
            System.in.read();
        }
        catch (Exception e)
        {
            System.err.println("Error occurred in service: " + e.toString());
        }
        finally
        {
            setup.finalize();
        }
    }
}
```

The constructors are:

* `ServerNodeSetup(String node_name, int tcp_port, String[] args)` - default flags, with command line options
* `ServerNodeSetup(String node_name, int tcp_port)` - default flags, no command line options
* `ServerNodeSetup(String node_name, int tcp_port, int flags)` - custom flags
* `ServerNodeSetup(String node_name)` - TCP port 0

`SecureServerNodeSetup` has the same constructors. A TCP port of 0 lets the operating system choose a free port.
The port that was chosen can be read with `setup.getTcpTransport().getListenPort()`.

## Accessing the Transports

The node setup object keeps references to the transports it created. They can be accessed with `getTcpTransport()`,
`getLocalTransport()`, and `getHardwareTransport()`, which return [TcpTransport](../TcpTransport.html),
[LocalTransport](../LocalTransport.html), and [HardwareTransport](../HardwareTransport.html). A transport that was
not enabled is `null`.

## Timeouts

Timeouts are set on [RobotRaconteurNode](../RobotRaconteurNode.html), normally after node setup. The values are in
milliseconds:

```java
RobotRaconteurNode.s().setRequestTimeout(30000);
RobotRaconteurNode.s().setTransportInactivityTimeout(600000);
RobotRaconteurNode.s().setEndpointInactivityTimeout(600000);
```

## Advanced Use of Node Setup

### Change Flags and Allowed Overrides

The node setup classes use the flags in [RobotRaconteurNodeSetupFlags](../RobotRaconteurNodeSetupFlags.html) to
control how the node is set up, and which settings may be overridden from the command line. The flags are a Java
enum. Use `swigValue()` to get the integer value, and combine values with `|`. This example from the test suite
enables only the TCP transport and starts the server:

```java
ServerNodeSetup setup = new ServerNodeSetup(
    "com.robotraconteur.testing.TestService2", 0,
    RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_ENABLE_TCP_TRANSPORT.swigValue() |
        RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_TCP_TRANSPORT_START_SERVER.swigValue());
```

To use custom flags together with command line options, use the
`RobotRaconteurNodeSetup(String node_name, int tcp_port, int flags, int allowed_overrides, String[] args)`
constructor of the base class.

### Add Custom Command Line Options

[CommandLineConfigParser](../CommandLineConfigParser.html) parses the command line options. Custom options can be
added to the parser and read after node setup. Create the parser, set the defaults, add the extra options, parse
the command line, and pass the parser to the `RobotRaconteurNodeSetup(CommandLineConfigParser config)` constructor:

```java
CommandLineConfigParser config = new CommandLineConfigParser(
    RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SERVER_DEFAULT_ALLOWED_OVERRIDE.swigValue());
config.setDefaults("experimental.my_node", 62222,
                   RobotRaconteurNodeSetupFlags.RobotRaconteurNodeSetupFlags_SERVER_DEFAULT.swigValue());
config.addStringOption("my-option", "An extra option for this program");
config.parseCommandLine(args);

RobotRaconteurNodeSetup setup = new RobotRaconteurNodeSetup(config);
try
{
    String my_option = config.getOptionOrDefaultAsString("my-option", "default value");
    // ...
}
finally
{
    setup.finalize();
}
```

### Manual Node Setup

The transports can also be created directly, without a node setup class. This is how the test programs set up
their nodes:

```java
TcpTransport t = new TcpTransport();
t.startServer(62222);
t.enableNodeAnnounce();
t.enableNodeDiscoveryListening();
RobotRaconteurNode.s().registerTransport(t);

LocalTransport t2 = new LocalTransport();
t2.startServerAsNodeName("experimental.my_node");
RobotRaconteurNode.s().registerTransport(t2);

RobotRaconteurNode.s().registerServiceType(new experimental__service_example1Factory());

// ...

// Shut down the node when done
RobotRaconteurNode.s().shutdown();
```

When the node is set up manually, `RobotRaconteurNode.s().shutdown()` must be called before the program exits.
