# Java Services

Robot Raconteur is an object-oriented client-service RPC framework. Services expose objects, which clients use
through "object references", sometimes called "proxies". See the framework
[Introduction](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html) for an overview.

The object types and their members are defined in service definitions. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html).
Java uses `RobotRaconteurGen` to generate "thunk" source from the service definitions. See
[Thunk Source Generation](java_thunk_generation.html).

For each object type, the thunk source contains a Java interface with a method for each member. Services implement
these interfaces with classes that provide the real functionality. Robot Raconteur creates the object references
and member proxies that clients use to reach the members from a remote node.

## Registering Services

Services are registered with `RobotRaconteurNode.s().registerService()`. It takes the name of the service, the name
of the service definition of the root object, and the root object. An optional fourth parameter is a
[ServiceSecurityPolicy](../ServiceSecurityPolicy.html); see [Service Security](#service-security). The root object
must implement an interface generated from the service definition. See
[Implementing Service Objects](#implementing-service-objects).

```java
MyObjectImpl obj = new MyObjectImpl();
ServerContext ctx = RobotRaconteurNode.s().registerService("my_service", "experimental.service_example1", obj);
```

The service type must be registered with `registerServiceType()` first, and the node must be configured to accept
incoming connections. See [Node Setup](java_node_setup.html). A service can be removed with
`RobotRaconteurNode.s().closeService("my_service")`.

## Server Context

Each service is managed by a [ServerContext](../ServerContext.html). It interacts with the node to send and receive
messages, and manages the service objects and client connections. It is returned by `registerService()`, passed to
[IRRServiceObject](../IRRServiceObject.html), and is available during a member call from the static method
`ServerContext.getCurrentServerContext()`.

## Server Endpoints

Each connected client has a server endpoint. During a member call, the static method
[ServerEndpoint](../ServerEndpoint.html)`.getCurrentEndpoint()` returns the endpoint ID of the calling client as a
`long`. The endpoint ID identifies the client, for example to select which client a callback is sent to.
`ServerEndpoint.getCurrentAuthenticatedUser()` returns the [AuthenticatedUser](../AuthenticatedUser.html) of the
calling client, if the client is authenticated.

## Service Paths

Each object in a service has a "service path" that identifies the object. See
[Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html).
During a member call, the static method `ServerContext.getCurrentServicePath()` returns the service path of the
object being called.

## Implementing Service Objects

Services expose implementations of object types to clients. The implementation contains the real functionality of
the service. For example, a robot driver object might command a robot through a vendor API, or a planner object
might generate robot plans. Robot Raconteur does not care what the object does; it provides access to the object
members from a remote node. It is up to the service developer to decide what object, member, and value types to
use. Using standard service definitions is recommended where possible.

The thunk source contains an interface and a "default implementation" for each object type. The interface has a
method for each member. The default implementation, named with `_default_impl` appended to the object name, is a
basic class that implements the interface. A service class can implement the interface directly, or extend the
default implementation and override the methods it needs. The rest of this page assumes the default implementation
is used.

Consider this service definition:

```
service experimental.service_example1

stdver 0.10

object MyObject
    property double my_property
    function void my_function()
end
```

The generated interface (simplified):

```java
package experimental.service_example1;

@RobotRaconteurServiceObjectInterface
public interface MyObject
{
    double get_my_property();
    void set_my_property(double value);
    void my_function();
}
```

The generated default implementation (simplified):

```java
public class MyObject_default_impl implements MyObject
{
    protected double rrvar_my_property;
    public double get_my_property() { return rrvar_my_property; }
    public void set_my_property(double value) { rrvar_my_property = value; }
    public void my_function() { throw new UnsupportedOperationException(); }
}
```

Properties are stored in a protected field named with an `rrvar_` prefix. Functions and objrefs throw
`UnsupportedOperationException` and must be overridden. **The generated property accessors are not synchronized.**

An implementation of `MyObject` that extends the default implementation:

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class MyObjectImpl extends MyObject_default_impl
{
    @Override public synchronized void set_my_property(double value)
    {
        if (value < 0.0)
        {
            throw new IllegalArgumentException("my_property must not be negative");
        }
        rrvar_my_property = value;
    }

    @Override public synchronized double get_my_property()
    {
        return rrvar_my_property;
    }

    @Override public void my_function()
    {
        double p;
        synchronized (this)
        {
            p = rrvar_my_property;
        }
        System.out.println("my_property is currently: " + p);
    }
}
```

This implementation checks the value of `my_property`, and prints the current value when `my_function` is called.
The `synchronized` methods protect `rrvar_my_property`. This is needed because member calls come from the node
thread pool, and several threads may call members at the same time. See
[Multithreading and Asynchronous Operations](java_threads_and_async.html).

Exceptions thrown by a member are sent to the client and thrown there. Robot Raconteur exceptions (subclasses of
[RobotRaconteurException](../RobotRaconteurException.html)) keep their type. `IllegalArgumentException`,
`IllegalStateException`, and `NullPointerException` are sent as the Robot Raconteur `InvalidArgument`,
`InvalidOperation`, and `NullValue` errors. Other exceptions are sent as a
[RobotRaconteurRemoteException](../RobotRaconteurRemoteException.html) that carries the Java class name.

Service objects in Java are always called synchronously. The asynchronous `async_<Object>` interfaces are only used
by clients; a Java service object cannot implement members asynchronously.

### `IRRServiceObject` Interface

Members such as `pipe`, `wire`, and `callback` are initialized by the service after the object is registered or
returned by an objref. A service object can implement [IRRServiceObject](../IRRServiceObject.html) to be notified
when initialization is complete. `rRInitServiceObject(ServerContext context, String service_path)` is called after
the member objects have been set.

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class MyObjectImpl extends MyObject_default_impl implements IRRServiceObject
{
    protected ServerContext ctx;
    protected String this_service_path;

    @Override public void rRInitServiceObject(ServerContext context, String service_path)
    {
        // Save ctx and service_path for later use
        ctx = context;
        this_service_path = service_path;

        // Do other initialization tasks here
    }

    // ... other members
}
```

### Property Members

Properties let clients get and set a value on the service object. A property may use any value type. Each property
generates a `get_` and a `set_` method in the interface. For example:

```
property double my_property
```

The service implements the accessors, or uses the ones in the default implementation:

```java
@Override public synchronized double get_my_property()
{
    // Return the current property value here
    return rrvar_my_property;
}

@Override public synchronized void set_my_property(double value)
{
    // Set the property value here
    rrvar_my_property = value;
}
```

If a property is declared `readonly`, only `get_` is generated in the interface. If it is declared `writeonly`,
only `set_` is generated. (The default implementation always has both.)

### Function Members

Functions let clients call a function on the service object. They may have zero or more value type parameters, and
return a value or `void`. They may be normal functions or generator functions.

#### Normal Functions

Normal functions are Java methods with the same name as the member. For example:

```
function double addTwoNumbers(int32 a, double b)
function void do_something()
```

An implementation:

```java
@Override public double addTwoNumbers(int a, double b)
{
    return (double)a + b;
}

@Override public void do_something()
{
    // Do the operation
}
```

#### Generator Functions

Generator functions return a generator instead of a value. A generator is similar to an iterator, or can implement
a coroutine. See [Clients](java_client.html#generator-functions) for the three generator types, and how the
parameters and return values are mapped. Scalar numbers in generators are passed as arrays.

The service returns an object that implements [Generator1](../Generator1.html), [Generator2](../Generator2.html),
or [Generator3](../Generator3.html). The easiest way is to extend [SyncGenerator1](../SyncGenerator1.html),
[SyncGenerator2](../SyncGenerator2.html), or [SyncGenerator3](../SyncGenerator3.html), which implement the
asynchronous methods by calling the synchronous `next()`, `close()`, and `abort()`. For returning the values of an
existing `java.util.Iterator`, use [IteratorGenerator](../IteratorGenerator.html).

An example service definition with a generator function that counts to 100 from a given start:

```
service experimental.service_example2

stdver 0.10

object MyObject
    function int32{generator} count_to_100(int32 start)
end
```

The generated interface method is:

```java
Generator2<int[]> count_to_100(int start);
```

An implementation of `MyObject` and its generator:

```java
import com.robotraconteur.*;
import experimental.service_example2.*;

class CountTo100Generator extends SyncGenerator2<int[]>
{
    int count;
    boolean aborted = false;
    boolean closed = false;

    public CountTo100Generator(int start)
    {
        count = start;
    }

    @Override public synchronized int[] next()
    {
        if (aborted)
        {
            // Throw OperationAbortedException if the generator was aborted
            throw new OperationAbortedException("Generator aborted");
        }

        if (closed || count > 100)
        {
            // Throw StopIterationException if the generator is complete or closed
            closed = true;
            throw new StopIterationException("");
        }

        return new int[] {count++};
    }

    @Override public synchronized void close()
    {
        closed = true;
    }

    @Override public synchronized void abort()
    {
        aborted = true;
    }
}

public class MyObjectImpl extends MyObject_default_impl
{
    @Override public Generator2<int[]> count_to_100(int start)
    {
        if (start < 1 || start > 100)
        {
            throw new IllegalArgumentException("start must be between 1 and 100");
        }

        return new CountTo100Generator(start);
    }
}
```

The generator returns values until it is finished. When it runs out of values or is closed, it throws
[StopIterationException](../StopIterationException.html). When it is aborted, it throws
[OperationAbortedException](../OperationAbortedException.html). Abort should be used when changes made by the
generator should not be kept, or when the generator represents a physical motion, like a robot trajectory, that
must be stopped quickly.

### Event Members

Events let the service notify all connected clients that something has happened. Events may have zero or more value
type parameters. For example:

```
event somethingHappened(string what, double when)
```

generates these methods in the interface:

```java
void addsomethingHappenedListener(Action2<String, Double> listener);
void removesomethingHappenedListener(Action2<String, Double> listener);
```

When the object is registered, the service adds a listener that forwards the event to all connected clients. The
default implementation stores the listeners in a protected `java.util.Vector` named with an `rrvar_` prefix. To fire
the event, call each listener:

```java
// In the class extending MyObject_default_impl
public void fire_event(String what, double when)
{
    synchronized (rrvar_somethingHappened)
    {
        for (Action2<String, Double> a : rrvar_somethingHappened)
        {
            a.action(what, when);
        }
    }
}
```

The iRobot Create example fires its `bump` event the same way. See [Examples](java_examples.html).

### ObjRef Members

ObjRef members give access to other objects in the service. See
[Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html)
for more information on objrefs and service paths. For example:

```
objref MyOtherObject other_object
```

generates a `get_` method that the service implements:

```java
class MyOtherObjectImpl extends MyOtherObject_default_impl
{
    // TODO: Implement the other object
}

// In the object owning the other_object member:
MyOtherObjectImpl other_object = new MyOtherObjectImpl();

@Override public MyOtherObject get_other_object()
{
    // Return a new object, or an existing object
    return other_object;
}
```

ObjRefs indexed with `int32` or `string` pass the index as a parameter (`int ind` or `String ind`). See
[Clients](java_client.html#objref-members) for the forms of the method. The service decides which object to return
for an index. If the index is not valid, throw `IllegalArgumentException`. The multi-camera webcam example uses an
`int32` indexed objref; see [Examples](java_examples.html).

### Pipe Members

Pipes provide reliable (or optionally unreliable) streams of packets between client and service, in either
direction. See [Pipe](../Pipe.html). For example:

```
pipe double[] sensordata
```

generates:

```java
Pipe<double[]> get_sensordata();
void set_sensordata(Pipe<double[]> value);
```

Pipes are initialized when the root object is registered, or after the object is returned by an objref. The service
calls the `set_` method with a pipe server. The service object keeps the pipe, and sets a connect callback with
`setPipeConnectCallback()`. Each time a client connects, the callback is called with a new `Pipe<T>.PipeEndpoint`
that the service uses to send and receive packets with that client. To reject the connection, the callback can
throw an exception, which is passed back to the client.

```java
Pipe<double[]> sensordata_pipe;

@Override public Pipe<double[]> get_sensordata()
{
    return sensordata_pipe;
}

@Override public void set_sensordata(Pipe<double[]> value)
{
    sensordata_pipe = value;
    sensordata_pipe.setPipeConnectCallback((ep) -> {
        ep.addPacketReceivedListener((ep2) -> {
            while (ep2.available() > 0)
            {
                double[] data = ep2.receivePacket();
                // Echo the packet back to the client
                ep2.sendPacket(data);
            }
        });
    });
}
```

Pipes declared `readonly` can only send packets on the service side. Pipes declared `writeonly` can only receive
packets on the service side.

The helper class [PipeBroadcaster](../PipeBroadcaster.html) sends the same packets to every connected client. It
should only be used with `readonly` pipes. It has optional flow control that tracks how many packets are "in
flight" and pauses sending to a client if this exceeds the maximum backlog. (This only works with reliable pipes.)

For `readonly` pipes, the default implementation creates a `PipeBroadcaster` automatically and stores it in a field
named with an `rrvar_` prefix. For pipes that are not `readonly`, the default implementation does not support the
pipe, and the service must override `get_` and `set_` as shown above.

An example for a `readonly` version of the `sensordata` pipe, using `IRRServiceObject` to set the maximum backlog:

```java
public class MyObjectImpl extends MyObject_default_impl implements IRRServiceObject
{
    @Override public void rRInitServiceObject(ServerContext context, String service_path)
    {
        // Set the maximum backlog to avoid overloading the transport
        rrvar_sensordata.setMaxBacklog(3);
    }

    protected synchronized void sendData(double[] data)
    {
        // Check that rrvar_sensordata has been initialized
        if (rrvar_sensordata != null)
        {
            // Send the packet without waiting for completion
            rrvar_sensordata.asyncSendPacket(data, () -> {});
        }
    }
}
```

`asyncSendPacket()` is used so that `sendData()` does not block the thread. `sendPacket()` is also available. The
webcam example uses a `PipeBroadcaster` to stream images; see [Examples](java_examples.html).

### Callback Members

Callbacks let the service call a function on a specific client. For example:

```
callback double addTwoNumbersOnClient(int32 a, double b)
```

generates:

```java
Callback<Func2<Integer,Double,Double>> get_addTwoNumbersOnClient();
void set_addTwoNumbersOnClient(Callback<Func2<Integer,Double,Double>> value);
```

The service object stores the [Callback](../Callback.html) passed to `set_`. The default implementation stores it in
a field named with an `rrvar_` prefix. The service gets a proxy for a client's function with
`getClientFunction(long endpoint)`, using the endpoint ID from `ServerEndpoint.getCurrentEndpoint()`.

```
service experimental.service_example3

stdver 0.10

object MyObject
    function void other_function()
    callback double addTwoNumbersOnClient(int32 a, double b)
end
```

An implementation that calls the client that most recently called `other_function()`:

```java
import com.robotraconteur.*;
import experimental.service_example3.*;

public class MyObjectImpl extends MyObject_default_impl
{
    long client_id = 0;

    @Override public synchronized void other_function()
    {
        // Store the endpoint ID of the calling client
        client_id = ServerEndpoint.getCurrentEndpoint();
    }

    protected double invoke_add(int a, double b)
    {
        Func2<Integer, Double, Double> cb;
        synchronized (this)
        {
            if (client_id == 0)
            {
                throw new IllegalStateException("No client has called other_function()");
            }
            // Get a proxy to the client callback
            cb = rrvar_addTwoNumbersOnClient.getClientFunction(client_id);
        }
        return cb.func(a, b);
    }
}
```

Callbacks can be called on any connected client. The choice of client depends on the purpose of the callback. If
the client has not set a function, or has disconnected, the call fails with an exception. The iRobot Create example
uses a callback to request a song from the client; see [Examples](java_examples.html).

### Wire Members

Wires provide the "most recent" value of a signal. They are typically used for real-time signals, such as a robot
joint angle. See [Wire](../Wire.html). For example:

```
wire double[2] currentposition
```

generates:

```java
Wire<double[]> get_currentposition();
void set_currentposition(Wire<double[]> value);
```

Scalar numbers in wires are sent as arrays; a `wire double` uses `Wire<double[]>`.

Wires can be declared `readonly` or `writeonly`. If neither is specified, values can be sent in both directions.
Most service designs use `readonly` or `writeonly` wires. `readonly` wires send values from the service to the
client. `writeonly` wires send values from the client to the service.

The helper classes [WireBroadcaster](../WireBroadcaster.html) and
[WireUnicastReceiver](../WireUnicastReceiver.html) are recommended:

* For `readonly` wires, `WireBroadcaster` sends the same `OutValue` to all connected clients. The service sets the
  value with `setOutValue()`.
* For `writeonly` wires, `WireUnicastReceiver` provides the `InValue` from the most recently connected client. If
  another client connects, the older connection is closed. Use client locking to stop other clients from connecting.
  See [Clients](java_client.html#object-locking). The service reads the value with `getInValue()`, or adds a
  listener with `addInValueListener()`.

Both helpers also handle peek and poke requests. The default implementation creates a `WireBroadcaster` for
`readonly` wires and a `WireUnicastReceiver` for `writeonly` wires, and stores them in fields named with an `rrvar_`
prefix. For wires that are neither, the default implementation does not support the wire, and the service must
override `get_` and `set_`.

Wires are typically used with a (soft) real-time control loop, such as a robot feedback loop. The following example
implements the first-order discrete-time system y\[n\] = -a\*y\[n-1\] + b\*u\[n\] with wires for the input and
output:

```
service experimental.service_example4

stdver 0.10

object MyObject
    wire double y [readonly]
    wire double u [writeonly]
end
```

The service implementation:

```java
import com.robotraconteur.*;
import experimental.service_example4.*;

public class MyObjectImpl extends MyObject_default_impl implements IRRServiceObject
{
    double y_n1 = 0;
    double a = 0.1;
    double b = 0.1;

    @Override public void rRInitServiceObject(ServerContext context, String service_path)
    {
        // Received values expire after 250 ms
        rrvar_u.setInValueLifespan(250);
    }

    // Run one step of the discrete time system
    public synchronized void step()
    {
        // If either wire has not been initialized, return
        if (rrvar_y == null || rrvar_u == null)
        {
            return;
        }

        // Get "u". rrvar_u is a WireUnicastReceiver<double[]> created by MyObject_default_impl
        double u = 0;
        try
        {
            u = rrvar_u.getInValue()[0];
        }
        catch (ValueNotSetException e)
        {
            // No input available, or the input has expired
            u = 0;
        }

        double y = -a * y_n1 + b * u;

        // rrvar_y is a WireBroadcaster<double[]> created by MyObject_default_impl
        rrvar_y.setOutValue(new double[] {y});

        // Save y for the next iteration
        y_n1 = y;
    }
}
```

`setInValueLifespan()` gives the received input value a finite lifespan. If the client disconnects or stops sending
data, the value expires, so stale data is not used. `step()` must be called periodically, for example from a loop in
`main()`, a thread, or a timer created with `RobotRaconteurNode.s().createTimer()`.

For a device like a robot or a sensor, the wires send feedback and receive commands instead of driving a software
system. The iRobot Create and Reynard examples use a `WireBroadcaster` for their state wires; see
[Examples](java_examples.html).

If the service does not use a helper class, it must implement `get_` and `set_` itself and set callbacks on the
[Wire](../Wire.html) passed to `set_`: `setWireConnectCallback()` for new connections, `setPeekInValueCallback()`,
`setPeekOutValueCallback()`, and `setPokeOutValueCallback()`. These are usually set in the `set_` method, which is
called once. Managing wire connections manually is rarely needed.

### Memory Members

Memories let clients read and write a memory segment on the service. The memory types and their Java classes are
listed in [Clients](java_client.html#memory-members).

For example:

```
memory double[] datahistory
```

generates a `get_` method that the service implements:

```java
double[] my_data = new double[1000];

@Override public ArrayMemory<double[]> get_datahistory()
{
    return new ArrayMemory<double[]>(my_data);
}
```

The service forwards read and write requests to the returned memory object. The memory classes
([ArrayMemory](../ArrayMemory.html), [MultiDimArrayMemory](../MultiDimArrayMemory.html), and the pod and namedarray
versions) do not provide any locking. Extend them and override `read()` and `write()` if the application needs
locking or other checks. A multidimensional memory is created from a [MultiDimArray](../MultiDimArray.html):

```java
MultiDimArray my_data2 = new MultiDimArray(new int[] {100, 100}, new double[10000]);

@Override public MultiDimArrayMemory<double[]> get_datahistory2()
{
    return new MultiDimArrayMemory<double[]>(my_data2);
}
```

Memory members are rarely used. They should only be used when a device has a real shared memory region, such as a
ring buffer or a set of registers, or when a very large data set is accessed randomly by clients. The webcam example
uses memories; see [Examples](java_examples.html).

## Service Security

Services are secured with a [ServiceSecurityPolicy](../ServiceSecurityPolicy.html), passed to `registerService()`.
The constructor takes a user authenticator and a map of policies. The usual authenticator is
[PasswordFileUserAuthenticator](../PasswordFileUserAuthenticator.html), which checks usernames, password hashes,
and privileges from a string in the password file format. A custom authenticator can implement
[IUserAuthenticator](../IUserAuthenticator.html). See
[Security](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/security.html).

```java
// Username, password hash, and privileges; one user per line. Passwords are MD5 hashed
String password_auth_data =
    "user1 79e262a81dd19d40ae008f74eb59edce objectlock\n" +
    "user2 309825a0951b3cf1f25e27b61cee8243 objectlock\n" +
    "superuser1 11e5dfc68422e697563a4253ba360615 objectlock,objectlockoverride\n";

// Create the service object
MyObjectImpl obj = new MyObjectImpl();

HashMap<String, String> policies = new HashMap<String, String>();
policies.put("requirevaliduser", "true");
policies.put("allowobjectlock", "true");

// Create the password authenticator
PasswordFileUserAuthenticator auth = new PasswordFileUserAuthenticator(password_auth_data);

// Create the security policy
ServiceSecurityPolicy security = new ServiceSecurityPolicy(auth, policies);

// Register the service with the security policy
RobotRaconteurNode.s().registerService("my_service", "experimental.service_example1", obj, security);
```

This example has two normal users, `user1` and `user2`, and a superuser, `superuser1`. The superuser has the
`objectlockoverride` privilege, which allows it to release any lock, no matter which user created it. The MD5
hashes can be generated with `RobotRaconteurGen --md5passwordhash <password>`. See the
[RobotRaconteurGen Utility](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/robotraconteurgen.html).
In a real service, the password data should be read from a file, so that users can be added and removed.

## Object Locking

Clients can request object locks to get exclusive access. There are three kinds of lock: user locks, client locks,
and monitor locks. See
[Object Locking](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/locking.html) and
[Clients](java_client.html#object-locking).

### User Locks and Client Locks

User locks and client locks only require that the `allowobjectlock` policy is set, that the client is
authenticated, and that the user has the `objectlock` privilege. The service then handles locking automatically. The
service can also create and release locks for clients with these [ServerContext](../ServerContext.html) methods:

* `requestObjectLock(String servicepath, String username)`
* `requestClientObjectLock(String servicepath, String username, long endpoint)`
* `releaseObjectLock(String servicepath, String username, boolean override_)`
* `getObjectLockUsername(String servicepath)`

### Monitor Locks

Monitor locks are thread-exclusive locks. A service object that can be monitor locked must implement
[IRobotRaconteurMonitorObject](../IRobotRaconteurMonitorObject.html), which has methods to enter and exit the lock.
The enter and exit calls may come from different threads of the thread pool, so a lock that is not owned by a
thread, such as `java.util.concurrent.Semaphore`, should be used. (`ReentrantLock` and `synchronized` cannot be
released from a different thread.)

```java
import java.util.concurrent.Semaphore;
import java.util.concurrent.TimeUnit;
import com.robotraconteur.*;

public class MyObjectImpl extends MyObject_default_impl implements IRobotRaconteurMonitorObject
{
    protected final Semaphore monitor_lock = new Semaphore(1);

    @Override public void robotRaconteurMonitorEnter()
    {
        monitor_lock.acquireUninterruptibly();
    }

    @Override public void robotRaconteurMonitorEnter(int timeout)
    {
        if (timeout < 0)
        {
            robotRaconteurMonitorEnter();
            return;
        }
        try
        {
            if (!monitor_lock.tryAcquire(timeout, TimeUnit.MILLISECONDS))
            {
                throw new OperationTimeoutException("Timed out waiting for monitor lock");
            }
        }
        catch (InterruptedException e)
        {
            throw new OperationAbortedException("Interrupted waiting for monitor lock");
        }
    }

    @Override public void robotRaconteurMonitorExit()
    {
        monitor_lock.release();
    }
}
```

The service can also use `monitor_lock` itself when it needs to stop clients from accessing data, such as a memory
region, while it is changed.

**Unlike client and user locks, monitor locks are not enforced. Clients must request monitor locks voluntarily.**

## Service Attributes

Service attributes help clients find services during discovery. The attributes are sent to clients in the
discovery information ([ServiceInfo2](../ServiceInfo2.html)`.Attributes`). In Java, the attributes are a
`Map<String,Object>`, following the same rules as `varvalue{string}`. The attributes must not contain types defined
in service definitions, since the client may not be able to unpack them.

```java
MyRobotImpl robot = new MyRobotImpl();

HashMap<String, Object> attributes = new HashMap<String, Object>();
attributes.put("description", "My awesome robot!");
attributes.put("location", "Robotics lab");

ServerContext ctx = RobotRaconteurNode.s().registerService("my_robot", "experimental.my_robot", robot);
ctx.setServiceAttributes(attributes);
```

## Releasing Objects

When a service object is returned by an objref, the service keeps a reference to it. To release the object, call
`releaseServicePath()` on the [ServerContext](../ServerContext.html) with the service path of the object. The service
path can be found with [IRRServiceObject](../IRRServiceObject.html), or with `ServerContext.getCurrentServicePath()`
during a member call. All connected clients are notified that the path was released. If the service path contains
sensitive information such as a session token, use `releaseServicePath(String path, long[] endpoints)`, which only
notifies the listed client endpoints.

```java
// During a member call on the object that owns objref "o6"
ServerContext.getCurrentServerContext().releaseServicePath(ServerContext.getCurrentServicePath() + ".o6");
```

## Not Available in Java

* Service object members cannot be implemented asynchronously.
* There is no `_abstract_default_impl` class. Extend `<Object>_default_impl`, or implement the interface directly.
* The server service listener (`ServerContext::ServerServiceListener` in C++) is not available.
