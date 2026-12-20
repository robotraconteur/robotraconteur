package com.robotraconteur;

/**
 * Client ID for use with {@link ServiceSubscription} and {@link ServiceInfo2Subscription}.
 *
 * <p>The {@code ServiceSubscriptionClientID} stores the NodeID and ServiceName of a connected service. It is used as
 * the key in the maps returned by {@link ServiceSubscription#getConnectedClients()} and
 * {@link ServiceInfo2Subscription#getDetectedServiceInfo2()}.</p>
 */
public class ServiceSubscriptionClientID
{
    /**
     * The NodeID of the connected service.
     */
    public NodeID NodeID;
    /**
     * The ServiceName of the connected service.
     */
    public String ServiceName;

    /**
     * Construct a {@code ServiceSubscriptionClientID}.
     *
     * @param node_id The NodeID
     * @param service_name The ServiceName
     */
    public ServiceSubscriptionClientID(NodeID node_id, String service_name)
    {
        this.NodeID = new NodeID(node_id);
        this.ServiceName = service_name;
    }

    ServiceSubscriptionClientID(WrappedServiceSubscriptionClientID id1)
    {
        this.NodeID = new NodeID(id1.getNodeID());
        this.ServiceName = id1.getServiceName();
    }

    /**
     * Compare to another {@code ServiceSubscriptionClientID}.
     *
     * @param id2 The other client ID
     * @return true if the NodeID and ServiceName are equal
     */
    @Override public boolean equals(Object id2)
    {
        if (!(id2 instanceof ServiceSubscriptionClientID))
            return false;
        ServiceSubscriptionClientID id3 = (ServiceSubscriptionClientID)id2;
        return (this.NodeID.equals(id3.NodeID)) && (this.ServiceName.equals(id3.ServiceName));
    }

    /**
     * Returns a hash code computed from the NodeID and ServiceName.
     *
     * @return The hash code
     */
    @Override public int hashCode()
    {
        return this.NodeID.toString().hashCode() + this.ServiceName.hashCode();
    }
}
