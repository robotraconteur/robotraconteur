package com.robotraconteur;

/**
 * Contains information about a service found using discovery.
 *
 * <p>{@code ServiceInfo2} contains information about a service required to connect to the service, metadata, and the
 * service attributes.</p>
 *
 * <p>{@code ServiceInfo2} structures are returned by {@code RobotRaconteurNode.findServiceByType()} and
 * {@link ServiceInfo2Subscription}.</p>
 */
public class ServiceInfo2
{
    /**
     * The name of the service.
     */
    public String Name;
    /**
     * The fully qualified type of the root object in the service.
     */
    public String RootObjectType;
    /**
     * The fully qualified types the root object implements.
     */
    public String[] RootObjectImplements;
    /**
     * Candidate URLs to connect to the service.
     */
    public String[] ConnectionURL;
    /**
     * Service attributes.
     */
    public java.util.HashMap<String, Object> Attributes;
    /**
     * The NodeID of the node that owns the service.
     */
    public NodeID NodeID;
    /**
     * The NodeName of the node that owns the service.
     */
    public String NodeName;

    /**
     * Construct an empty {@code ServiceInfo2}.
     */
    public ServiceInfo2()
    {}

    /**
     * Construct a {@code ServiceInfo2} from the native service information.
     *
     * <p>This constructor is used internally.</p>
     *
     * @param i2 The native service information
     */
    public ServiceInfo2(ServiceInfo2Wrapped i2)
    {
        Name = i2.getName();
        NodeID = new NodeID(i2.getNodeID().toString());
        NodeName = i2.getNodeName();
        RootObjectType = i2.getRootObjectType();
        java.util.ArrayList<String> impl = new java.util.ArrayList<String>();
        for (int j2 = 0; j2 < i2.getRootObjectImplements().size(); j2++)
        {
            String impl2 = i2.getRootObjectImplements().get(j2);
            impl.add(impl2);
        }
        RootObjectImplements = impl.toArray(new String[0]);
        Attributes = (java.util.HashMap<String, Object>)RobotRaconteurNode.s().unpackVarType(i2.getAttributes());
        if (i2.getAttributes() != null)
            i2.getAttributes().delete();
        java.util.ArrayList<String> con = new java.util.ArrayList<String>();
        for (int j3 = 0; j3 < i2.getConnectionURL().size(); j3++)
        {
            String con2 = i2.getConnectionURL().get(j3);
            con.add(con2);
        }
        ConnectionURL = con.toArray(new String[0]);
    }
}
