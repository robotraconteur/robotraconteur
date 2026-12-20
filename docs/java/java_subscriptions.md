# Java Subscriptions

Subscriptions automate the lifecycle of client connections. There are three kinds:

| Subscription Type | Description | Created with |
| ---               | ---         | ---          |
| Service Subscription | Subscribe to a specific service using a URL | `RobotRaconteurNode.s().subscribeService()` |
| Service Type Subscription | Subscribe to all services of a specific type, optionally with a filter | `RobotRaconteurNode.s().subscribeServiceByType()` |
| ServiceInfo2 Subscription | Track services as they are detected and lost, without connecting | `RobotRaconteurNode.s().subscribeServiceInfo2()` |

The first two return a [ServiceSubscription](../ServiceSubscription.html), and the third returns a
[ServiceInfo2Subscription](../ServiceInfo2Subscription.html). Call `close()` on a subscription when it is no longer
needed. Subscriptions are closed automatically when the node shuts down.

## Service Subscriptions

A service subscription keeps a robust connection to a service. It is created with `subscribeService()`, which takes
the service URL (or an array of URLs), and optionally a username, credentials, and the object type. The subscription
tries to keep the connection open, and reconnects if the connection fails or is lost. The retry delay can be changed
with `setConnectRetryDelay()`.

The connected client is returned by `getDefaultClient()`, which throws an exception if no client is connected, or
`getDefaultClientWait(int timeout)`, which waits up to `timeout` milliseconds for the connection. The asynchronous
version is `asyncGetDefaultClient()`. Get the client right before using it, rather than storing it, so the most
recent connection is used if the client was reconnected.

When using `pipe` or `wire` members, use [PipeSubscription](../PipeSubscription.html) and
[WireSubscription](../WireSubscription.html). They connect to the members automatically, and reconnect when the
client reconnects.

An example of using a `ServiceSubscription` to call a function:

```java
ServiceSubscription sub = RobotRaconteurNode.s().subscribeService("rr+tcp://localhost:62222?service=my_service");

// Wait up to 5 seconds for the client to connect
experimental.service_example1.MyObject obj = sub.getDefaultClientWait(5000);

// obj is now a connected client that can be used normally
obj.my_function();
```

Next, a client using `WireSubscription` for the first order system service from
[Services](java_service.html#wire-members). Scalar numbers in wires are sent as arrays, so the wire type is
`double[]`:

```java
ServiceSubscription sub = RobotRaconteurNode.s().subscribeService("rr+tcp://localhost:62222?service=filter_service");

// Create wire subscriptions for input "u" and output "y"
WireSubscription<double[]> u_sub = sub.<double[]>subscribeWire("u");
u_sub.setIgnoreInValue(true); // Only use "u" to send values
WireSubscription<double[]> y_sub = sub.<double[]>subscribeWire("y");

long start = System.currentTimeMillis();

// Use a Rate to keep a steady loop period
Rate rate = RobotRaconteurNode.s().createRate(100);

while (true)
{
    rate.sleep();

    if (!y_sub.waitInValueValid(0))
    {
        continue;
    }
    double y = y_sub.getInValue()[0];

    double t = (System.currentTimeMillis() - start) / 1000.0;
    double u = Math.sin(t);

    u_sub.setOutValueAll(new double[] {u});

    System.out.println("y=" + y + ", u=" + u);
}
```

Using wire subscriptions means the program does not need to manage the client connections itself.
`WireSubscription.getInValue()` throws [ValueNotSetException](../ValueNotSetException.html) if no value is
available. A listener can be added with `addWireValueChangedListener()`, and `PipeSubscription` has
`addPipePacketReceivedListener()`, `receivePacket()`, `receivePacketWait()`, and `asyncSendPacketAll()`.

The Java library does not have `TryGetDefaultClient()` or `TryGetInValue()`. Use `getDefaultClientWait()` and
`waitInValueValid()` instead, or catch the exception.

## Subscription Filters

`subscribeServiceByType()` and `subscribeServiceInfo2()` take an array of service types to connect to or track,
and an optional [ServiceSubscriptionFilter](../ServiceSubscriptionFilter.html) to choose which services are used.
The filter has public fields:

| Field | Description |
| ---   | ---         |
| `Nodes` | `ServiceSubscriptionFilterNode[]`: allowed nodes, by `NodeID` and/or `NodeName`, with optional `Username` and `Credentials` for authentication |
| `ServiceNames` | `String[]`: allowed service names |
| `TransportSchemes` | `String[]`: allowed transport schemes, for example `rr+tcp` |
| `Predicate` | `Func1<ServiceInfo2, Boolean>`: a function that returns `true` if the service should be used |
| `MaxConnections` | Maximum number of clients to connect |

See [ServiceSubscriptionFilterNode](../ServiceSubscriptionFilterNode.html).

## Service Type Subscriptions

Service type subscriptions connect to all services that implement a type and pass the filter. They are created with
`subscribeServiceByType()`, and return a [ServiceSubscription](../ServiceSubscription.html). More than one client
may be connected. The connected clients are returned by `getConnectedClients()` as a
`Map<ServiceSubscriptionClientID, Object>`. See [ServiceSubscriptionClientID](../ServiceSubscriptionClientID.html).

An example of connecting with a filter:

```java
ServiceSubscriptionFilter filter = new ServiceSubscriptionFilter();
filter.MaxConnections = 8; // Limit to 8 connections
filter.ServiceNames = new String[] {"my_service"}; // Require a specific service name

ServiceSubscriptionFilterNode node_filter1 = new ServiceSubscriptionFilterNode();
node_filter1.NodeName = "my_fancy_node"; // Require a specific node name
ServiceSubscriptionFilterNode node_filter2 = new ServiceSubscriptionFilterNode();
node_filter2.NodeName = "another_fancy_node"; // Another allowed node name
filter.Nodes = new ServiceSubscriptionFilterNode[] {node_filter1, node_filter2};

ServiceSubscription sub = RobotRaconteurNode.s().subscribeServiceByType(
    new String[] {"experimental.service_example1.MyObject"}, filter);

// Give a few seconds for clients to connect
Thread.sleep(2500);

// Now use the connected clients
for (Object c : sub.getConnectedClients().values())
{
    if (!(c instanceof experimental.service_example1.MyObject))
    {
        continue;
    }
    ((experimental.service_example1.MyObject)c).my_function();
}
```

The filter is optional. Setting `MaxConnections` is recommended, since otherwise the subscription may connect to
more services than the program can handle.

Listeners for connections and disconnections can be added with `addConnectListener()` and
`addDisconnectListener()`. Both take an `Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>`:

```java
sub.addConnectListener((subscription, id, client) -> {
    System.out.println("Client connected: " + id.NodeID.toString() + "," + id.ServiceName);
});
```

A `ServiceSubscription` created by type can also use wire and pipe subscriptions, created with `subscribeWire()` and
`subscribePipe()`. More than one client may be connected and sending data to these members. If only one client is
expected, set `MaxConnections = 1` in the filter, or use `subscribeService()` with a specific URL.
`subscribeSubObject()` returns a [SubObjectSubscription](../SubObjectSubscription.html) for an object reached by a
service path from the root object.

The clients returned by `getConnectedClients()` are managed by the subscription, so it may disconnect and reconnect
them at any time. To keep a client connected, "claim" it with `claimClient(Object client)`. A claimed client is no
longer managed by the subscription. When finished, return it to the subscription with `releaseClient(Object client)`.

## ServiceInfo2 Subscription

ServiceInfo2 subscriptions track services as they are detected and lost. They do not create client connections.
An example use is a dialog that lists the available services and updates as they come and go. Information about
the detected services is returned as [ServiceInfo2](../ServiceInfo2.html) objects.

ServiceInfo2 subscriptions are created with `subscribeServiceInfo2()`, which takes an array of service types and an
optional filter. The detected services are returned by `getDetectedServiceInfo2()` as a
`Map<ServiceSubscriptionClientID, ServiceInfo2>`. Listeners are added with `addServiceDetectedListener()` and
`addServiceLostListener()`, which take an `Action3<ServiceInfo2Subscription, ServiceSubscriptionClientID, ServiceInfo2>`.

```java
ServiceInfo2Subscription sub = RobotRaconteurNode.s().subscribeServiceInfo2(
    new String[] {"experimental.service_example1.MyObject"});

// Give a few seconds for services to be detected
Thread.sleep(2500);

// Print the currently detected services
for (ServiceInfo2 info : sub.getDetectedServiceInfo2().values())
{
    System.out.println("Name: " + info.Name);
    System.out.println("ConnectionURL: " + String.join(", ", info.ConnectionURL));
}

// Add listeners
sub.addServiceDetectedListener((subscription, id, info) -> {
    System.out.println("Service detected: " + info.Name + " " + String.join(", ", info.ConnectionURL));
});

sub.addServiceLostListener((subscription, id, info) -> {
    System.out.println("Service lost: " + info.Name);
});

// Continue with the program, or wait to watch services come and go
```
