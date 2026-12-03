# Java Clients

Robot Raconteur is an object-oriented client-service RPC framework. Services expose objects, which clients use
through "object references", sometimes called "proxies". See the framework
[Introduction](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/introduction.html) for an overview.

The object types and their members are defined in service definitions. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html).
Java uses `RobotRaconteurGen` to generate "thunk" source from the service definitions. See
[Thunk Source Generation](java_thunk_generation.html).

For each object type, the thunk source contains a Java interface with a method for each member. The client uses
this interface to work with the service. The object reference returned by the node is a "stub" class that
implements the interface and calls the remote node as needed. The stub also implements a second interface,
`async_<Object>`, with asynchronous versions of the property, function, and objref members.

Clients can choose between synchronous and asynchronous versions of most operations. Synchronous operations block
the current thread. Asynchronous operations return immediately and call a handler when the operation completes. See
[Multithreading and Asynchronous Operations](java_threads_and_async.html).

The examples on this page use the following service definition:

```
service example.my_service

stdver 0.10

object MyObject
    property double my_property
    function double addTwoNumbers(int32 a, double b)
    function void do_something()
    function double{generator} addManyNumbers(int32 a, double{generator} b)
    function double{generator} getSequence(int32 a, double b)
    function void sendSequence(int32 a, double{generator} b)
    event somethingHappened(string what, double when)
    objref MyOtherObject other_object
    objref MyOtherObject[] other_object1
    objref MyOtherObject{int32} other_object2
    objref MyOtherObject{string} other_object3
    pipe double[] sensordata
    callback double addTwoNumbersOnClient(int32 a, double b)
    wire double[2] currentposition
    memory double[] datahistory
    memory double[*] datahistory2
end

object MyOtherObject
    function void some_function()
end
```

The generated Java code is in package `example.my_service`, and the service factory class is
`example__my_serviceFactory`. Register it before connecting:

```java
import com.robotraconteur.*;
import example.my_service.*;

RobotRaconteurNode.s().registerServiceType(new example__my_serviceFactory());
```

## Creating Client Connections

Creating a client connection requires a node that has been set up. See [Node Setup](java_node_setup.html).

Connections are created with `RobotRaconteurNode.s().connectService()` or
`RobotRaconteurNode.s().asyncConnectService()`. These take a service URL (or an array of candidate URLs), an
optional username and credentials, an optional client listener, an optional object type, and for the asynchronous
version a handler and a timeout. The connection returns an `Object`, which is cast to the generated interface:

```java
// Assume that the node has been set up
String url = "rr+tcp://localhost:62222?service=my_service";
MyObject c = (MyObject)RobotRaconteurNode.s().connectService(url);

// The connection "c" is now ready for use
```

An asynchronous example:

```java
String url = "rr+tcp://localhost:62222?service=my_service";
RobotRaconteurNode.s().asyncConnectService(url, null, null, null, null, (c1, err) -> {
    if (err != null)
    {
        // Handle a connection error
        System.out.println("Connection failed: " + err.getMessage());
        return;
    }
    MyObject c = (MyObject)c1;
    // "c" is now ready for use
}, 5000);

// Continue with other tasks; the handler is called when the connection completes
```

The last parameter is the timeout in milliseconds. Use `RobotRaconteurNode.RR_TIMEOUT_INFINITE` (`-1`) for no
timeout.

### Robot Raconteur URLs

URLs are used to connect to services. See
[Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html)
for the URL format.

### Authentication

Services may require authentication. Authentication uses a username and a credentials map of type
`Map<String,Object>`. If the username is `null` and the credentials are `null`, the connection is anonymous.
Usually the credentials map contains a `password` entry:

```java
String url = "rr+tcp://localhost:62222?service=my_service";
HashMap<String, Object> credentials = new HashMap<String, Object>();
credentials.put("password", "password123");
MyObject c = (MyObject)RobotRaconteurNode.s().connectService(url, "myusername", credentials);
```

### Client Listener

The optional `listener` parameter receives client events. It is an
`Action3<ServiceStub, ClientServiceListenerEventType, Object>`. The event types are listed in
[ClientServiceListenerEventType](../ClientServiceListenerEventType.html). For
`ClientServiceListenerEventType_ServicePathReleased`, the third parameter is the released service path as a
`String`; for other events it is `null`.

```java
String url = "rr+tcp://localhost:62222?service=my_service";
MyObject c = (MyObject)RobotRaconteurNode.s().connectService(url, null, null, (stub, evt, param) -> {
    switch (evt)
    {
    case ClientServiceListenerEventType_ClientClosed:
        System.out.println("Client connection has closed");
        break;
    case ClientServiceListenerEventType_TransportConnectionClosed:
        System.out.println("Client connection has been lost");
        break;
    default:
        break;
    }
});
```

### Object Type

The optional `objecttype` parameter specifies the fully qualified object type that the client expects. Its use is
recommended, since a service may return a newer subclass that the client does not understand. If `objecttype` is
specified, the service returns that type if it supports it. This is one of the main ways that Robot Raconteur
supports forward compatibility with newer devices.

```java
MyObject c = (MyObject)RobotRaconteurNode.s().connectService(
    url, null, null, null, "example.my_service.MyObject");
```

## Disconnecting Clients

Clients are disconnected automatically when the node shuts down, so it is normally not necessary to disconnect.
To close a connection, use `RobotRaconteurNode.s().disconnectService(c)` or
`RobotRaconteurNode.s().asyncDisconnectService(c, handler, timeout)`, where the handler is an `Action`.

## Subscriptions

Service subscriptions can be used instead of connecting and disconnecting directly. Subscriptions manage the client
lifecycle automatically, and are recommended in most situations. See [Subscriptions](java_subscriptions.html).

## Client Members

The thunk source generates member proxies to access the members of the remote service object. Each member type
has its own form in the generated interface. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html)
for more information on the member types.

The asynchronous examples below cast the object reference to the asynchronous interface:

```java
async_MyObject c_async = (async_MyObject)c;
```

All asynchronous member methods take a handler and a timeout in milliseconds as the last two parameters. The handler
receives a `RuntimeException` that is `null` on success.

### Property Members

Properties let clients get and set a value on the service object. A property may use any value type. Each property
generates a `get_` method and a `set_` method. For example:

```
property double my_property
```

generates these methods in the `MyObject` interface:

```java
double get_my_property();
void set_my_property(double value);
```

Example:

```java
double current_value = c.get_my_property();
System.out.println("my_property is currently: " + current_value);

c.set_my_property(1.234);
```

If a property is declared `readonly`, `set_` is not generated. If it is declared `writeonly`, `get_` is not
generated.

The asynchronous versions in `async_MyObject` are:

```java
void async_get_my_property(Action2<Double,RuntimeException> rr_handler, int rr_timeout);
void async_set_my_property(double value, Action1<RuntimeException> rr_handler, int rr_timeout);
```

Example:

```java
c_async.async_get_my_property((val, err) -> {
    if (err != null)
    {
        System.out.println("Error occurred getting property value: " + err.getMessage());
        return;
    }
    System.out.println("my_property is currently: " + val);
}, 5000);

c_async.async_set_my_property(1.234, (err) -> {
    if (err != null)
    {
        System.out.println("Error occurred setting property value: " + err.getMessage());
        return;
    }
    System.out.println("my_property value set successful");
}, 5000);
```

### Function Members

Functions let clients call a function on the service object. Functions have zero or more value type parameters, and
return a value or `void`. A function can be a normal function, or a generator function that returns a generator.

#### Normal Functions

Normal functions are generated as Java methods with the same name as the member. For example:

```
function double addTwoNumbers(int32 a, double b)
function void do_something()
```

generate:

```java
double addTwoNumbers(int a, double b);
void do_something();
```

Example:

```java
double result = c.addTwoNumbers(10, 1.234);
System.out.println("addTwoNumbers result: " + result);

c.do_something();
```

The asynchronous versions are named with an `async_` prefix:

```java
void async_addTwoNumbers(int a, double b, Action2<Double,RuntimeException> rr_handler, int rr_timeout);
void async_do_something(Action1<RuntimeException> rr_handler, int rr_timeout);
```

Example:

```java
c_async.async_addTwoNumbers(10, 1.234, (ret, err) -> {
    if (err != null)
    {
        System.out.println("Error occurred invoking function: " + err.getMessage());
        return;
    }
    System.out.println("addTwoNumbers returned: " + ret);
}, 5000);

c_async.async_do_something((err) -> {
    if (err != null)
    {
        System.out.println("Error occurred invoking function: " + err.getMessage());
        return;
    }
    System.out.println("do_something() invocation successful");
}, 5000);
```

#### Generator Functions

Generator functions return a generator instead of a value. A generator is similar to an iterator, and can also be
used as a coroutine. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html)
for more discussion of generators.

A client calls `next()` repeatedly until no more values are available, an exception is thrown, or the client closes
or aborts the generator. When the generator has no more values, `next()` throws
[StopIterationException](../StopIterationException.html). There are three kinds of generator, depending on whether
`next()` takes a parameter and whether it returns a value:

| Generator Type | Has Return | Has Parameter | Java Interface |
| ---            | ---        | ---           | ---            |
| Type 1         | Yes        | Yes           | [Generator1](../Generator1.html)`<ReturnType,ParamType>` |
| Type 2         | Yes        | No            | [Generator2](../Generator2.html)`<ReturnType>` |
| Type 3         | No         | Yes           | [Generator3](../Generator3.html)`<ParamType>` |

The generator parameter is not included in the function parameters; it is passed to `next()` instead.

**Scalar numbers in generators are passed as arrays.** A `double{generator}` uses `double[]` for each value, and a
`uint8{generator}` uses `UnsignedBytes`. Each array normally holds one element.

##### Type 1 Generators

```
function double{generator} addManyNumbers(int32 a, double{generator} b)
```

generates:

```java
Generator1<double[],double[]> addManyNumbers(int a);
```

Example:

```java
Generator1<double[],double[]> gen = c.addManyNumbers(10);
try
{
    for (double i : new double[] {1.2, 3.4, 5.6})
    {
        double[] next_res = gen.next(new double[] {i});
        System.out.println("addManyNumbers generator result: " + next_res[0]);
    }
    gen.close();
}
catch (StopIterationException e)
{
    System.out.println("addManyNumbers no more values");
}
```

##### Type 2 Generators

```
function double{generator} getSequence(int32 a, double b)
```

generates:

```java
Generator2<double[]> getSequence(int a, double b);
```

Example:

```java
Generator2<double[]> gen = c.getSequence(10, 1.23);
try
{
    while (true)
    {
        double[] next_res = gen.next();
        System.out.println("getSequence generator result: " + next_res[0]);
    }
}
catch (StopIterationException e)
{
    System.out.println("getSequence no more values");
}
```

[Generator2](../Generator2.html) also has `nextAll()`, which calls `next()` until the generator is finished and
returns the values in a `List`:

```java
List<double[]> all_values = c.getSequence(10, 1.23).nextAll();
```

##### Type 3 Generators

```
function void sendSequence(int32 a, double{generator} b)
```

generates:

```java
Generator3<double[]> sendSequence(int a);
```

Example:

```java
Generator3<double[]> gen = c.sendSequence(10);
for (double i : new double[] {1.2, 3.4, 5.6})
{
    gen.next(new double[] {i});
}
gen.close();
```

##### Asynchronous Generator Functions

Generator functions also have asynchronous versions in the `async_` interface. The handler receives the generator:

```java
void async_addManyNumbers(int a, Action2<Generator1<double[],double[]>, RuntimeException> rr_handler,
                          int rr_timeout);
```

The generator interfaces have `asyncNext()`, `asyncClose()`, and `asyncAbort()` methods for asynchronous use.

#### Generator Clients

The generator returned to the client implements [Generator1](../Generator1.html),
[Generator2](../Generator2.html), or [Generator3](../Generator3.html), and communicates with the generator on the
service. `close()` ends the generator normally. `abort()` ends it and signals the service that the operation should
be abandoned; after an abort, `next()` throws [OperationAbortedException](../OperationAbortedException.html).

### Event Members

Events let the service notify all connected clients that something has happened. Events may have zero or more value
type parameters. In Java, each event generates `add<name>Listener()` and `remove<name>Listener()` methods. The event
name is used as written in the service definition, so the first letter is not capitalized. For example:

```
event somethingHappened(string what, double when)
```

generates:

```java
void addsomethingHappenedListener(Action2<String, Double> listener);
void removesomethingHappenedListener(Action2<String, Double> listener);
```

The listener type is an `Action` interface with one type parameter per event parameter. Primitive types are boxed,
so `double` becomes `Double`. An event without parameters uses [Action](../Action.html).

```java
c.addsomethingHappenedListener((what, when) -> {
    System.out.println("something happened: " + what);
});
```

Listeners are called from the node thread pool. See [Multithreading and Asynchronous Operations](java_threads_and_async.html).

### ObjRef Members

ObjRef members give access to other objects in the service. See
[Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html)
for more information on objrefs and service paths. For example:

```
objref MyOtherObject other_object
```

generates a method named with a `get_` prefix:

```java
MyOtherObject get_other_object();
```

Example:

```java
MyOtherObject obj2 = c.get_other_object();
obj2.some_function();
```

ObjRefs may be indexed with `int32` or `string`:

```
objref MyOtherObject[] other_object1
objref MyOtherObject{int32} other_object2
objref MyOtherObject{string} other_object3
```

generate:

```java
MyOtherObject get_other_object1(int ind);
MyOtherObject get_other_object2(int ind);
MyOtherObject get_other_object3(String ind);
```

An objref of type `varobject` returns `Object`, which must be cast to the expected type.

The asynchronous versions are prefixed with `async_get_`:

```java
c_async.async_get_other_object2(12345, (obj, err) -> {
    if (err != null)
    {
        System.out.println("Error occurred invoking objref: " + err.getMessage());
        return;
    }

    // Use the objref
    ((async_MyOtherObject)obj).async_some_function((err2) -> {
        if (err2 != null)
        {
            System.out.println("Error occurred invoking function: " + err2.getMessage());
        }
    }, 5000);
}, 5000);
```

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

The `set_` method is used by the service. Clients use `get_` to retrieve the pipe, and `connect()` to create a pipe
endpoint. `connect(int index)` selects an endpoint index; `-1` selects any available index.

**Scalar numbers in pipes are sent as arrays.** A `pipe double` uses `Pipe<double[]>`, with one element in each
packet.

```java
Pipe<double[]> sensordata = c.get_sensordata();
Pipe<double[]>.PipeEndpoint sensordata_ep = sensordata.connect(-1);
sensordata_ep.sendPacket(new double[] {1.23, 4.56});
double[] recv_data = sensordata_ep.receivePacketWait(100);
System.out.println("Got recv_data len: " + recv_data.length);
sensordata_ep.close();
```

Pipes can also be used asynchronously. Getting the pipe from the object reference never blocks, since the pipe
client exists locally.

```java
Pipe<double[]> sensordata = c.get_sensordata();

// Connect the pipe asynchronously
sensordata.asyncConnect(-1, (sensordata_ep, err) -> {
    if (err != null)
    {
        System.out.println("Connecting pipe failed: " + err.getMessage());
        return;
    }

    // Add a listener to be notified when packets arrive
    sensordata_ep.addPacketReceivedListener((ep) -> {
        while (ep.available() > 0)
        {
            double[] recv_data = ep.receivePacket();
            System.out.println("Got recv_data len: " + recv_data.length);
        }
    });

    // Asynchronously send a packet
    sensordata_ep.asyncSendPacket(new double[] {1.23, 4.56}, (packet_number, err2) -> {
        if (err2 != null)
        {
            System.out.println("Sending pipe packet failed: " + err2.getMessage());
        }
    });
}, 5000);
```

These examples use only some of the methods of [Pipe](../Pipe.html) and its nested `PipeEndpoint` class. See the
API documentation for the full list.

Pipes declared `readonly` can only receive packets on the client side. Pipes declared `writeonly` can only send
packets on the client side.

### Callback Members

Callbacks let the service call a function on a specific client. The definition is like a `function` member, except
that the keyword is `callback` and generators are not supported. For example:

```
callback double addTwoNumbersOnClient(int32 a, double b)
```

generates:

```java
Callback<Func2<Integer,Double,Double>> get_addTwoNumbersOnClient();
void set_addTwoNumbersOnClient(Callback<Func2<Integer,Double,Double>> value);
```

The callback is a [Callback](../Callback.html) object. Its type parameter is a `Func` interface for callbacks that
return a value, or an `Action` interface for `void` callbacks. Primitive types are boxed. Clients set the function
to call with `setFunction()`:

```java
c.get_addTwoNumbersOnClient().setFunction((a, b) -> {
    System.out.println("Service invoked callback with parameters " + a + " and " + b);
    return a + b;
});
```

The callback does not support asynchronous operation. The function is called from the node thread pool.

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

**Scalar numbers in wires are sent as arrays.** A `wire double` uses `Wire<double[]>` with a one-element array.

Clients call `connect()` to create a wire connection, which streams values in both directions:

```java
Wire<double[]> currentposition = c.get_currentposition();

// Connect a WireConnection to receive streaming updates
Wire<double[]>.WireConnection currentposition_cn = currentposition.connect();
currentposition_cn.setOutValue(new double[] {1.23, 4.56});
if (currentposition_cn.waitInValueValid(100))
{
    double[] in_value = currentposition_cn.getInValue();
    System.out.println("Got in_value len: " + in_value.length);

    // Get the TimeSpec of the current InValue
    TimeSpec in_value_ts = currentposition_cn.getLastValueReceivedTime();
}
```

A listener can be added to be notified when a new value arrives:

```java
currentposition_cn.addWireValueListener((cn, value, time) -> {
    System.out.println("New value: " + value[0]);
});
```

`getInValue()`, `setOutValue()`, and `getLastValueReceivedTime()` do not block, since they are meant for streaming
real-time data. `getInValue()` throws [ValueNotSetException](../ValueNotSetException.html) if no value has been
received. Use `getInValueValid()` to check if a value is available. In asynchronous code, use
`asyncConnect(handler, timeout)` instead of `connect()`, and do not use `waitInValueValid()`.

Sometimes a client only needs to read the `InValue` or set the `OutValue` once, without a streaming connection. The
"peek" and "poke" methods work like property get and set:

```java
Wire<double[]> currentposition = c.get_currentposition();

currentposition.pokeOutValue(new double[] {1.23, 4.56});
double[] in_value = currentposition.peekInValue();
System.out.println("Got in_value len: " + in_value.length);
```

`peekInValue()`, `peekOutValue()`, and `pokeOutValue()` are synchronous. The asynchronous versions are
`asyncPeekInValue()`, `asyncPeekOutValue()`, and `asyncPokeOutValue()`. The asynchronous peek handlers also receive
the [TimeSpec](../TimeSpec.html) of the value:

```java
currentposition.asyncPeekInValue((value, ts, err) -> {
    if (err != null)
    {
        System.out.println("Peek failed: " + err.getMessage());
        return;
    }
    System.out.println("Peeked value: " + value[0]);
}, 5000);
```

Wires may be declared `readonly` or `writeonly`. For `readonly` wires the client can only use the `InValue`. For
`writeonly` wires the client can only use the `OutValue`.

### Memory Members

Memories are used to read and write a memory segment on the service. Memories may be numeric arrays, numeric
multidimarrays, pod arrays, pod multidimarrays, namedarray arrays, or namedarray multidimarrays. The memory class
depends on the type:

| Type | Java Memory Class | Buffer type |
|---   | ---               | ---         |
| numeric array | [ArrayMemory](../ArrayMemory.html) | numeric Java array, for example `double[]` or `UnsignedBytes` |
| numeric multidimarray | [MultiDimArrayMemory](../MultiDimArrayMemory.html) | [MultiDimArray](../MultiDimArray.html) |
| pod array | [PodArrayMemory](../PodArrayMemory.html) | array of the pod class |
| pod multidimarray | [PodMultiDimArrayMemory](../PodMultiDimArrayMemory.html) | [PodMultiDimArray](../PodMultiDimArray.html) |
| namedarray array | [NamedArrayMemory](../NamedArrayMemory.html) | array of the namedarray class |
| namedarray multidimarray | [NamedMultiDimArrayMemory](../NamedMultiDimArrayMemory.html) | [NamedMultiDimArray](../NamedMultiDimArray.html) |

The type parameter of the memory class is the Java array type, for example `ArrayMemory<double[]>`,
`ArrayMemory<UnsignedBytes>`, or `PodArrayMemory<MyPod[]>`.

For example:

```
memory double[] datahistory
```

generates:

```java
ArrayMemory<double[]> get_datahistory();
```

On the client, this returns the array memory client. This method never blocks.

```java
ArrayMemory<double[]> datahistory = c.get_datahistory();

// Get the length of the memory
long datahistory_len = datahistory.length();

// Read 100 elements starting at memory position 10 into read_buf
double[] read_buf = new double[100];
datahistory.read(10, read_buf, 0, 100);

// Write 20 elements from write_buf, starting at buffer position 15, to memory position 5
double[] write_buf = new double[100];
// TODO: fill write_buf with data
datahistory.write(5, write_buf, 15, 20);
```

A multidimensional memory:

```
memory double[*] datahistory2
```

generates:

```java
MultiDimArrayMemory<double[]> get_datahistory2();
```

Example:

```java
MultiDimArrayMemory<double[]> datahistory2 = c.get_datahistory2();

// Get the dimensions of the memory
long[] datahistory2_dims = datahistory2.dimensions();

// Read a 10x10 segment starting at (20,5) into read_buf
MultiDimArray read_buf = new MultiDimArray(new int[] {10, 10}, new double[100]);
datahistory2.read(new long[] {20, 5}, read_buf, new long[] {0, 0}, new long[] {10, 10});

// Write a 10x10 segment from write_buf to memory position (5,10)
MultiDimArray write_buf = new MultiDimArray(new int[] {10, 10}, new double[100]);
// TODO: fill write_buf with data
datahistory2.write(new long[] {5, 10}, write_buf, new long[] {0, 0}, new long[] {10, 10});
```

The memory clients do not support asynchronous operations.

It is recommended that clients acquire a monitor lock before memory operations. See
[Monitor Locks](#monitor-locks).

## Object Locking

Clients can request user, client, and monitor locks. The lock types are discussed in
[Object Locking](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/locking.html). Locks are requested
and released with methods of [RobotRaconteurNode](../RobotRaconteurNode.html).

Locking normally requires the user to be authenticated, and to have the `objectlock` privilege.

### User Locks

User locks are requested with `requestObjectLock()` and the `RobotRaconteurObjectLockFlags_USER_LOCK` flag from
[RobotRaconteurObjectLockFlags](../RobotRaconteurObjectLockFlags.html).
[ObjectLockedException](../ObjectLockedException.html) is thrown if the object is already locked. The lock is
released with `releaseObjectLock()`:

```java
// Assume "c" is a connected client object reference
RobotRaconteurNode.s().requestObjectLock(c, RobotRaconteurObjectLockFlags.RobotRaconteurObjectLockFlags_USER_LOCK);

// If successful, the object is now locked for any session owned by the current user

// When done with the lock, release it
RobotRaconteurNode.s().releaseObjectLock(c);
```

The asynchronous versions are `asyncRequestObjectLock(obj, flags, handler, timeout)` and
`asyncReleaseObjectLock(obj, handler, timeout)`, where the handler is an `Action2<String,RuntimeException>`.

### Client Locks

Client locks are requested with `requestObjectLock()` and the `RobotRaconteurObjectLockFlags_CLIENT_LOCK` flag. The
object is then locked to the current client connection only:

```java
RobotRaconteurNode.s().requestObjectLock(c,
                                         RobotRaconteurObjectLockFlags.RobotRaconteurObjectLockFlags_CLIENT_LOCK);

// If successful, the object is now locked, only allowing the current connection to use the object

RobotRaconteurNode.s().releaseObjectLock(c);
```

An asynchronous example from the test suite:

```java
RobotRaconteurNode.s().asyncRequestObjectLock(
    c, RobotRaconteurObjectLockFlags.RobotRaconteurObjectLockFlags_CLIENT_LOCK, (ret, err) -> {
        if (err != null)
        {
            System.out.println("Lock failed: " + err.getMessage());
            return;
        }
        // ret is "OK" on success
    }, 5000);
```

### Monitor Locks

Monitor locks are single-thread locks on the service object. There is no asynchronous version, since a monitor lock
is a threaded concept. Monitor locks are acquired with `monitorEnter()` and released with `monitorExit()`. The Java
library has no scoped lock class, so use `try`/`finally` to make sure the lock is released:

```java
// Assume "c" is a connected client object reference
RobotRaconteurNode.s().monitorEnter(c, 1000);
try
{
    // The object is now monitor locked
}
finally
{
    RobotRaconteurNode.s().monitorExit(c);
}
```

`monitorEnter(Object obj)` without a timeout waits indefinitely.
