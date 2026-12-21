package com.robotraconteur;

/**
 * Subscription filter.
 *
 * <p>The subscription filter is used with
 * {@link RobotRaconteurNode#subscribeServiceByType(String[], ServiceSubscriptionFilter)} and
 * {@link RobotRaconteurNode#subscribeServiceInfo2(String[], ServiceSubscriptionFilter)} to decide which services
 * should be connected. Detected services that match the service type are checked against the filter before
 * connecting.</p>
 */
public class ServiceSubscriptionFilter
{
    /**
     * Array of nodes that should be connected. {@code null} or empty means match any node.
     */
    public ServiceSubscriptionFilterNode[] Nodes;
    /**
     * Array of service names that should be connected. {@code null} or empty means match any service name.
     */
    public String[] ServiceNames;
    /**
     * Array of transport schemes. {@code null} or empty means match any transport scheme.
     */
    public String[] TransportSchemes;
    /**
     * A user specified predicate function. If {@code null}, the predicate is not checked.
     *
     * <p>The predicate receives the {@link ServiceInfo2} of a detected service and returns true if the service
     * should be connected.</p>
     */
    public Func1<ServiceInfo2, Boolean> Predicate;
    /**
     * The maximum number of connections the subscription will create.
     */
    public int MaxConnections = 1000000;
}
