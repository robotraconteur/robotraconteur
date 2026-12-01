package com.robotraconteur;

/**
 * {@link ServiceSubscriptionManager} subscription connection information.
 *
 * <p>Contains the connection information for a {@code ServiceSubscriptionManager} subscription and the local name
 * of the subscription.</p>
 */
public class ServiceSubscriptionManagerDetails
{
    /**
     * The local name of the subscription.
     */
    public String Name;
    /**
     * The connection method to use, URL or service type.
     */
    public ServiceSubscriptionManager_CONNECTION_METHOD ConnectionMethod =
        ServiceSubscriptionManager_CONNECTION_METHOD.ServiceSubscriptionManager_CONNECTION_METHOD_DEFAULT;
    /**
     * The URLs to use for the subscription.
     */
    public String[] Urls;
    /**
     * The username to use for URLs (optional).
     */
    public String UrlUsername;
    /**
     * The credentials to use for URLs (optional).
     */
    public java.util.Map<String, Object> UrlCredentials;
    /**
     * The service types to use for the subscription.
     */
    public String[] ServiceTypes;
    /**
     * The filter to use for the subscription when the service type is used (optional).
     */
    public ServiceSubscriptionFilter Filter;
    /**
     * If the subscription is enabled.
     */
    public boolean Enabled = true;
}
