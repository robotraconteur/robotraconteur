package com.robotraconteur;

/**
 * Class to manage multiple subscriptions to services.
 *
 * <p>{@code ServiceSubscriptionManager} is used to manage multiple subscriptions to services. Subscriptions are
 * created using information contained in {@link ServiceSubscriptionManagerDetails} structures. The subscriptions can
 * connect using URLs or service types. The subscriptions can be enabled or disabled, and can be closed. Each
 * subscription is identified by a local name, and the resulting {@link ServiceSubscription} can be retrieved using
 * {@link #getSubscription(String)}.</p>
 */
public class ServiceSubscriptionManager
{
    WrappedServiceSubscriptionManager _subscription_manager;

    java.util.HashMap<String, ServiceSubscription> _subscriptions =
        new java.util.HashMap<String, ServiceSubscription>();

    WrappedServiceSubscriptionManagerDetails _ServiceSubscriptionManager_LoadDetails(
        ServiceSubscriptionManagerDetails details)
    {
        WrappedServiceSubscriptionManagerDetails details2 = new WrappedServiceSubscriptionManagerDetails();
        details2.setName(details.Name);
        details2.setConnectionMethod((ServiceSubscriptionManager_CONNECTION_METHOD)details.ConnectionMethod);
        if (details.Urls != null)
        {
            for (String s : details.Urls)
            {
                details2.getUrls().add(s);
            }
        }
        details2.setUrlUsername(details.UrlUsername != null ? details.UrlUsername : "");
        if (details.UrlCredentials != null)
        {
            details2.setUrlCredentials((MessageElementData)RobotRaconteurNode.s().packMapType(
                details.UrlCredentials, String.class, Object.class));
        }
        if (details.ServiceTypes != null)
        {
            for (String s : details.ServiceTypes)
            {
                details2.getServiceTypes().add(s);
            }
        }
        if (details.Filter != null)
        {
            details2.setFilter(RobotRaconteurNode.s().subscribeService_LoadFilter(details.Filter));
        }
        details2.setEnabled(details.Enabled);
        return details2;
    }

    /**
     * Construct a new {@code ServiceSubscriptionManager} with no subscriptions.
     */
    public ServiceSubscriptionManager()
    {
        _subscription_manager = new WrappedServiceSubscriptionManager();
    }

    /**
     * Construct a new {@code ServiceSubscriptionManager} and initialize the specified subscriptions.
     *
     * @param details The subscriptions to initialize, or {@code null}
     */
    public ServiceSubscriptionManager(ServiceSubscriptionManagerDetails[] details)
    {
        vector_wrappedservicesubscriptionmanagerdetails details2 =
            new vector_wrappedservicesubscriptionmanagerdetails();
        if (details != null)
        {
            for (ServiceSubscriptionManagerDetails d : details)
            {
                details2.add(_ServiceSubscriptionManager_LoadDetails(d));
            }
        }

        _subscription_manager = new WrappedServiceSubscriptionManager(details2);
    }

    /**
     * Add a subscription to the manager.
     *
     * @param details The subscription details
     */
    public void addSubscription(ServiceSubscriptionManagerDetails details)
    {
        _subscription_manager.addSubscription(_ServiceSubscriptionManager_LoadDetails(details));
    }

    /**
     * Remove a subscription from the manager and close it.
     *
     * <p>Same as {@link #removeSubscription(String, boolean)} with {@code close} set to true.</p>
     *
     * @param name The local name of the subscription to remove
     */
    public void removeSubscription(String name)
    {
        removeSubscription(name, true);
    }

    /**
     * Remove a subscription from the manager.
     *
     * @param name The local name of the subscription to remove
     * @param close If true, close the subscription
     */
    public void removeSubscription(String name, boolean close)
    {
        synchronized (this)
        {
            _subscription_manager.removeSubscription(name, close);
            if (close)
            {
                _subscriptions.remove(name);
            }
        }
    }

    /**
     * Enable a subscription.
     *
     * @param name The local name of the subscription to enable
     */
    public void enableSubscription(String name)
    {
        _subscription_manager.enableSubscription(name);
    }

    /**
     * Disable a subscription and close it.
     *
     * <p>Same as {@link #disableSubscription(String, boolean)} with {@code close} set to true.</p>
     *
     * @param name The local name of the subscription to disable
     */
    public void disableSubscription(String name)
    {
        disableSubscription(name, true);
    }

    /**
     * Disable a subscription.
     *
     * @param name The local name of the subscription to disable
     * @param close If true, close the subscription
     */
    public void disableSubscription(String name, boolean close)
    {
        _subscription_manager.disableSubscription(name, close);
    }

    /**
     * Get a subscription by name.
     *
     * <p>Same as {@link #getSubscription(String, boolean)} with {@code force_create} set to false.</p>
     *
     * @param name The local name of the subscription
     * @return The subscription, or {@code null} if it does not exist
     */
    public ServiceSubscription getSubscription(String name)
    {
        return getSubscription(name, false);
    }

    /**
     * Get a subscription by name.
     *
     * @param name The local name of the subscription
     * @param force_create If true, create the subscription if it does not exist
     * @return The subscription, or {@code null} if it does not exist
     */
    public ServiceSubscription getSubscription(String name, boolean force_create)
    {
        synchronized (this)
        {
            if (_subscriptions.containsKey(name))
            {
                return _subscriptions.get(name);
            }

            WrappedServiceSubscription s = _subscription_manager.getSubscription(name, force_create);
            if (s == null)
            {
                return null;
            }

            ServiceSubscription s2 = new ServiceSubscription(s);
            _subscriptions.put(name, s2);
            return s2;
        }
    }

    /**
     * Get if a subscription is connected.
     *
     * @param name The local name of the subscription
     * @return true if the subscription is connected
     */
    public boolean isConnected(String name)
    {
        return _subscription_manager.isConnected(name);
    }

    /**
     * Get if a subscription is enabled.
     *
     * @param name The local name of the subscription
     * @return true if the subscription is enabled
     */
    public boolean isEnabled(String name)
    {
        return _subscription_manager.isEnabled(name);
    }

    /**
     * Close the subscription manager and all subscriptions.
     *
     * <p>Same as {@link #close(boolean)} with {@code close_subscriptions} set to true.</p>
     */
    public void close()
    {
        close(true);
    }

    /**
     * Close the subscription manager.
     *
     * @param close_subscriptions If true, close all subscriptions
     */
    public void close(boolean close_subscriptions)
    {
        _subscription_manager.close(close_subscriptions);
        synchronized (this)
        {
            _subscriptions.clear();
        }
    }

    /**
     * Get the local names of all subscriptions.
     *
     * @return The local names of the subscriptions
     */
    public String[] getSubscriptionNames()
    {
        vectorstring s = _subscription_manager.getSubscriptionNames();
        String[] s2 = new String[s.size()];
        for (int i = 0; i < s.size(); i++)
        {
            s2[i] = s.get(i);
        }
        return s2;
    }

    /**
     * Get the details of all subscriptions.
     *
     * <p>The returned details contain the name, connection method, URLs, service types and enabled state of each
     * subscription. The username, credentials and filter are not returned.</p>
     *
     * @return The subscription details
     */
    public ServiceSubscriptionManagerDetails[] getSubscriptionDetails()
    {
        vector_wrappedservicesubscriptionmanagerdetails details = _subscription_manager.getSubscriptionDetails();
        ServiceSubscriptionManagerDetails[] details2 = new ServiceSubscriptionManagerDetails[details.size()];
        for (int i = 0; i < details.size(); i++)
        {
            details2[i] = new ServiceSubscriptionManagerDetails();
            WrappedServiceSubscriptionManagerDetails details3 = details.get(i);
            details2[i].Name = details3.getName();
            details2[i].ConnectionMethod = details3.getConnectionMethod();
            if (details3.getUrls() != null)
            {
                details2[i].Urls = details3.getUrls().toArray(new String[0]);
            }
            if (details3.getServiceTypes() != null)
            {
                details2[i].ServiceTypes = details3.getServiceTypes().toArray(new String[0]);
            }
            details2[i].Enabled = details3.getEnabled();
        }
        return details2;
    }
}
