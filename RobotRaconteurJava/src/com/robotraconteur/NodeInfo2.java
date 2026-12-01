package com.robotraconteur;

/**
 * Contains information about a node detected using discovery.
 *
 * <p>{@code NodeInfo2} contains information about a node detected using discovery. Node information is typically
 * not verified, and is used as a first step to detect available services.</p>
 *
 * <p>{@code NodeInfo2} structures are returned by {@code RobotRaconteurNode.findNodeByName()} and
 * {@code RobotRaconteurNode.findNodeByID()}.</p>
 */
public class NodeInfo2
{

    /**
     * The NodeID of the detected node.
     */
    public NodeID NodeID;
    /**
     * The NodeName of the detected node.
     */
    public String NodeName;
    /**
     * Candidate URLs to connect to the node.
     *
     * <p>The URLs for the node typically contain the node transport endpoint and the NodeID. A URL {@code service}
     * parameter must be appended to connect to a service.</p>
     */
    public String[] ConnectionURL;

    /**
     * Construct an empty {@code NodeInfo2}.
     */
    public NodeInfo2()
    {}

    /**
     * Construct a {@code NodeInfo2} from the native node information.
     *
     * <p>This constructor is used internally.</p>
     *
     * @param i The native node information
     */
    public NodeInfo2(WrappedNodeInfo2 i)
    {
        java.util.ArrayList<String> con = new java.util.ArrayList<String>();
        for (int j3 = 0; j3 < i.getConnectionURL().size(); j3++)
        {
            String con2 = i.getConnectionURL().get(j3);
            con.add(con2);
        }
        ConnectionURL = con.toArray(new String[0]);

        this.NodeID = i.getNodeID();
        this.NodeName = i.getNodeName();
    }
}
