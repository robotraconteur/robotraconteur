# Java Discovery

Discovery is used by clients to find services on the local machine or the local network. See
[Robot Raconteur Nodes and Communication](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/nodes_and_communication.html)
for an introduction to discovery.

The nodes and transports must be configured for discovery. [ClientNodeSetup](../ClientNodeSetup.html),
[ServerNodeSetup](../ServerNodeSetup.html), and [SecureServerNodeSetup](../SecureServerNodeSetup.html) enable
discovery by default. See [Node Setup](java_node_setup.html). When the transports are set up manually, call
`enableNodeDiscoveryListening()` on the client [TcpTransport](../TcpTransport.html), and
`enableNodeAnnounce()` on the server `TcpTransport`.

Subscriptions are often a better choice than the discovery functions, since they keep track of services and create
connections automatically. See [Subscriptions](java_subscriptions.html).

The Java library provides "service discovery" and "node discovery".

## Service Discovery

Service discovery finds services on the network. Use `RobotRaconteurNode.s().findServiceByType()`, or the
asynchronous `asyncFindServiceByType()`. They take the fully qualified object type to search for, and an array of
transport schemes to search. They return an array of [ServiceInfo2](../ServiceInfo2.html). The public fields of
`ServiceInfo2` include `Name`, `RootObjectType`, `RootObjectImplements`, `ConnectionURL`, `Attributes`, `NodeID`,
and `NodeName`. The `ConnectionURL` array can be passed directly to `connectService()`.

```java
import com.robotraconteur.*;
import experimental.service_example1.*;

public class FindServiceExample
{
    public static void main(String[] args) throws Exception
    {
        ClientNodeSetup setup = new ClientNodeSetup(args);
        try
        {
            RobotRaconteurNode.s().registerServiceType(new experimental__service_example1Factory());

            // Give the node a few seconds to receive discovery announcements
            Thread.sleep(5000);

            String obj_type = "experimental.service_example1.MyObject";
            String[] schemes = new String[] {"rr+tcp", "rr+local"};

            ServiceInfo2[] detected_services = RobotRaconteurNode.s().findServiceByType(obj_type, schemes);

            if (detected_services.length == 0)
            {
                System.err.println("Did not detect any services!");
                return;
            }

            // Print the discovered services
            for (ServiceInfo2 e : detected_services)
            {
                System.out.println("Name: " + e.Name);
                System.out.println("RootObjectType: " + e.RootObjectType);
                System.out.println("RootObjectImplements: " + String.join(", ", e.RootObjectImplements));
                System.out.println("ConnectionURL: " + String.join(", ", e.ConnectionURL));
                System.out.println();
            }

            // Connect to the first detected service
            MyObject c = (MyObject)RobotRaconteurNode.s().connectService(detected_services[0].ConnectionURL);

            // Client c is now connected
        }
        finally
        {
            setup.finalize();
        }
    }
}
```

The asynchronous version takes an `Action1<ServiceInfo2[]>` handler, and optionally a timeout:

```java
RobotRaconteurNode.s().asyncFindServiceByType(obj_type, schemes, (services) -> {
    for (ServiceInfo2 s : services)
    {
        System.out.println("Found: " + s.Name);
    }
});
```

## Node Discovery

Nodes can also be found directly, without looking at the services they provide. Use
`RobotRaconteurNode.s().findNodeByID()` and `RobotRaconteurNode.s().findNodeByName()` to find nodes by
[NodeID](../NodeID.html) and by NodeName. The asynchronous versions are `asyncFindNodeByID()` and
`asyncFindNodeByName()`. These return an array of [NodeInfo2](../NodeInfo2.html), with the fields `NodeID`,
`NodeName`, and `ConnectionURL`.

**The results of node discovery are not verified. They are the raw discovery information received from the
network.**

```java
ClientNodeSetup setup = new ClientNodeSetup(args);
try
{
    // Give the node a few seconds to receive discovery announcements
    Thread.sleep(5000);

    String node_name = "my_node_name";
    String[] schemes = new String[] {"rr+tcp", "rr+local"};

    NodeInfo2[] detected_nodes = RobotRaconteurNode.s().findNodeByName(node_name, schemes);

    if (detected_nodes.length == 0)
    {
        System.err.println("Did not detect any nodes!");
        return;
    }

    for (NodeInfo2 e : detected_nodes)
    {
        System.out.println("NodeID: " + e.NodeID.toString());
        System.out.println("NodeName: " + e.NodeName);
        System.out.println("ConnectionURL: " + String.join(", ", e.ConnectionURL));
        System.out.println();
    }
}
finally
{
    setup.finalize();
}
```

To search by NodeID, create the ID from a string with `new NodeID("...")` and call `findNodeByID()`.

The results of node discovery cannot be used to connect to services directly, since the URLs do not contain the
service name.

The node also keeps a cache of nodes it has detected. `RobotRaconteurNode.s().getDetectedNodes()` returns the IDs
of the detected nodes, and `getDetectedNodeCacheInfo(NodeID)` returns the cached [NodeInfo2](../NodeInfo2.html).
`updateDetectedNodes(String[] schemes)` refreshes the cache.
