package com.robotraconteur;

/**
 * Subscription filter node information.
 *
 * <p>Specify a node by NodeID and/or NodeName. Also allows specifying username and credentials. Used in
 * {@link ServiceSubscriptionFilter#Nodes}.</p>
 *
 * <p>When using username and credentials, secure transports and specified NodeID should be used. Using username and
 * credentials without a transport that verifies the NodeID could result in credentials being leaked.</p>
 */
public class ServiceSubscriptionFilterNode
{
    /**
     * The NodeID to match. {@code null} or an all zero NodeID will match any NodeID.
     */
    public NodeID NodeID;
    /**
     * The NodeName to match. Empty or {@code null} NodeName will match any NodeName.
     */
    public String NodeName;
    /**
     * The username to use for authentication. Should only be used with secure transports and verified NodeID.
     */
    public String Username;
    /**
     * The credentials to use for authentication. Should only be used with secure transports and verified NodeID.
     */
    public java.util.Map<String, Object> Credentials;
}
