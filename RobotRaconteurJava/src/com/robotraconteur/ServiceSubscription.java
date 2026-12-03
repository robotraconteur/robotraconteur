package com.robotraconteur;

import java.util.Enumeration;
import java.util.Vector;
import java.lang.ref.WeakReference;
import java.util.HashMap;
import java.util.Map;

/**
 * Subscription that automatically connects services and manages the lifecycle of connected services.
 *
 * <p>Created using {@link RobotRaconteurNode#subscribeService(String)} or
 * {@link RobotRaconteurNode#subscribeServiceByType(String[], ServiceSubscriptionFilter)}. The
 * {@code ServiceSubscription} class is used to automatically create and manage connections based on connection
 * criteria. {@code RobotRaconteurNode.subscribeService()} is used to create a robust connection to a service with a
 * specific URL. {@code RobotRaconteurNode.subscribeServiceByType()} is used to connect to services with a specified
 * type, filtered with a {@link ServiceSubscriptionFilter}. Subscriptions will create connections to matching services,
 * and will retry the connection if it fails or the connection is lost. This behavior allows subscriptions to be used
 * to create robust connections. The retry delay for connections can be modified using
 * {@link #setConnectRetryDelay(int)}.</p>
 *
 * <p>The currently connected clients can be retrieved using {@link #getConnectedClients()}. A single
 * "default client" can be retrieved using {@link #getDefaultClient()} or {@link #getDefaultClientWait(int)}.
 * Listeners for client connect and disconnect events can be added using
 * {@link #addConnectListener(Action3)} and {@link #addDisconnectListener(Action3)}. If the user wants to claim a
 * client, {@link #claimClient(Object)} and {@link #releaseClient(Object)} are used. Claimed clients will no longer
 * have their lifecycle managed by the subscription.</p>
 *
 * <p>Subscriptions can be used to create {@code pipe} and {@code wire} member subscriptions. These member
 * subscriptions aggregate the packets and values being received from all services. They can also act as a
 * "reverse broadcaster" to send packets and values to all services that are actively connected. See
 * {@link PipeSubscription} and {@link WireSubscription}.</p>
 */
public class ServiceSubscription
{
    class WrappedServiceSubscriptionDirectorJava extends WrappedServiceSubscriptionDirector
    {
        WeakReference<ServiceSubscription> subscription1;

        WrappedServiceSubscriptionDirectorJava(ServiceSubscription subscription)
        {
            subscription1 = new WeakReference<ServiceSubscription>(subscription);
        }

        @Override
        public void clientConnected(WrappedServiceSubscription subscription, WrappedServiceSubscriptionClientID id,
                                    WrappedServiceStub client)
        {
            ServiceSubscription s = subscription1.get();
            if (s == null)
                return;

            Object client2 = s.getClientStub(client);

            synchronized (s.connect_listeners)
            {
                for (Enumeration<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>> e =
                         s.connect_listeners.elements();
                     e.hasMoreElements();)
                {
                    Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> ee = e.nextElement();
                    ee.action(s, new ServiceSubscriptionClientID(id), client2);
                }
            }
        }

        @Override
        public void clientDisconnected(WrappedServiceSubscription subscription, WrappedServiceSubscriptionClientID id,
                                       WrappedServiceStub client)
        {
            ServiceSubscription s = subscription1.get();
            if (s == null)
                return;

            Object client2 = s.deleteClientStub(client);

            synchronized (s.disconnect_listeners)
            {
                for (Enumeration<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>> e =
                         s.disconnect_listeners.elements();
                     e.hasMoreElements();)
                {
                    Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> ee = e.nextElement();
                    ee.action(s, new ServiceSubscriptionClientID(id), client2);
                }
            }
        }

        @Override
        public void clientConnectFailed(WrappedServiceSubscription subscription, WrappedServiceSubscriptionClientID id,
                                        vectorstring url, HandlerErrorInfo err)
        {
            ServiceSubscription s = subscription1.get();
            if (s == null)
                return;

            String[] url1 = new String[url.size()];
            for (int i = 0; i < url1.length; i++)
            {
                url1[i] = url.get(i);
            }

            synchronized (s.connect_failed_listeners)
            {
                for (Enumeration<Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException>>
                         e = s.connect_failed_listeners.elements();
                     e.hasMoreElements();)
                {
                    Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException> ee =
                        e.nextElement();
                    ee.action(s, new ServiceSubscriptionClientID(id), url1,
                              RobotRaconteurExceptionUtil.errorInfoToException(err));
                }
            }
        }
    }

    Vector<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>> connect_listeners =
        new Vector<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>>();
    Vector<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>> disconnect_listeners =
        new Vector<Action3<ServiceSubscription, ServiceSubscriptionClientID, Object>>();
    Vector<Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException>>
        connect_failed_listeners =
            new Vector<Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException>>();
    HashMap<Integer, Object> client_stubs = new HashMap<Integer, Object>();

    Object getClientStub(WrappedServiceStub innerstub)
    {
        if (innerstub == null)
            return null;

        synchronized (this)
        {
            int id = innerstub.getObjectHeapID();

            if (id != 0 && client_stubs.containsKey(id))
            {
                return client_stubs.get(id);
            }
            else
            {
                if (id != 0)
                {
                    // The inner stub already has a stub that was not created here (asyncGetDefaultClient,
                    // findObjRef). Use it: a second stub would take over the inner stub's director and events.
                    Object existing;
                    synchronized (RRObjectHeap.objects)
                    {
                        existing = RRObjectHeap.objects.get(id);
                    }
                    if (existing instanceof ServiceStub)
                    {
                        client_stubs.put(id, existing);
                        return existing;
                    }
                }

                ServiceFactory f;

                f = RobotRaconteurNode.s().getServiceType(
                    innerstub.getRR_objecttype().getServiceDefinition().getName());

                Object stub = f.createStub(innerstub);
                int id2 = innerstub.getObjectHeapID();
                if (id2 == 0)
                    return null;
                client_stubs.put(id2, stub);
                return stub;
            }
        }
    }

    Object deleteClientStub(WrappedServiceStub innerstub)
    {
        if (innerstub == null)
            return null;

        synchronized (this)
        {
            int id = innerstub.getObjectHeapID();

            if (id != 0)
            {
                if (client_stubs.containsKey(id))
                {
                    Object stub = client_stubs.get(id);
                    client_stubs.remove(id);
                    return stub;
                }
            }
            return null;
        }
    }

    WrappedServiceSubscription _subscription;

    ServiceSubscription(WrappedServiceSubscription subscription)
    {
        _subscription = subscription;
        WrappedServiceSubscriptionDirectorJava director = new WrappedServiceSubscriptionDirectorJava(this);
        int id = RRObjectHeap.addObject(director);
        subscription.setRRDirector(director, id);
    }

    /**
     * Returns a map of connected clients.
     *
     * <p>The returned map contains the connected clients, keyed with {@link ServiceSubscriptionClientID}.</p>
     *
     * <p>Clients must be cast to the expected type, similar to the client returned by
     * {@code RobotRaconteurNode.connectService()}.</p>
     *
     * <p>Clients can be "claimed" using {@link #claimClient(Object)}. Once claimed, the subscription will stop
     * managing the lifecycle of the client.</p>
     *
     * <p>This function does not block.</p>
     *
     * @return The connected clients
     */
    public Map<ServiceSubscriptionClientID, Object> getConnectedClients()
    {
        HashMap<ServiceSubscriptionClientID, Object> o = new HashMap<ServiceSubscriptionClientID, Object>();
        map_subscriptionclients c1 = _subscription.getConnectedClients();

        vectorptr_subscriptionclientid c2 = RobotRaconteurJava.wrappedServiceSubscriptionClientsToVector(c1);

        for (int i = 0; i < c2.size(); i++)
        {
            WrappedServiceSubscriptionClientID id2 = c2.get(i);
            Object client = getClientStub(c1.get(id2));
            o.put(new ServiceSubscriptionClientID(id2), client);
        }

        return o;
    }

    /**
     * Close the subscription.
     *
     * <p>Subscriptions are automatically closed when the node is shut down.</p>
     */
    public void close()
    {
        _subscription.close();
    }

    /**
     * Claim a client that was connected by the subscription.
     *
     * <p>The subscription will automatically manage the lifecycle of the connected clients. The clients will be
     * automatically disconnected and/or reconnected as necessary. If the user wants to disable this behavior for a
     * specific client connection, the client connection can be "claimed".</p>
     *
     * @param client The client to be claimed
     * @throws UnsupportedOperationException if {@code client} is not a service stub
     */
    public void claimClient(Object client)
    {
        if (!(client instanceof ServiceStub))
        {
            throw new UnsupportedOperationException("Only service stubs can be monitored by RobotRaconteurNode");
        }
        ServiceStub s = (ServiceStub)client;

        _subscription.claimClient(s.rr_innerstub);
    }

    /**
     * Release a client previously claimed with {@link #claimClient(Object)}.
     *
     * <p>Lifecycle management is returned to the subscription.</p>
     *
     * @param client The client to release
     * @throws UnsupportedOperationException if {@code client} is not a service stub
     */
    public void releaseClient(Object client)
    {
        if (!(client instanceof ServiceStub))
        {
            throw new UnsupportedOperationException("Only service stubs can be monitored by RobotRaconteurNode");
        }
        ServiceStub s = (ServiceStub)client;

        _subscription.releaseClient(s.rr_innerstub);
    }

    /**
     * Get the connect retry delay in milliseconds.
     *
     * <p>The default connect retry delay is 2.5 seconds.</p>
     *
     * @return The connect retry delay in milliseconds
     */
    public int getConnectRetryDelay()
    {
        return (int)_subscription.getConnectRetryDelay();
    }

    /**
     * Set the connect retry delay in milliseconds.
     *
     * <p>The default connect retry delay is 2.5 seconds.</p>
     *
     * @param millis The connect retry delay in milliseconds
     */
    public void setConnectRetryDelay(int millis)
    {
        _subscription.setConnectRetryDelay(millis);
    }

    /**
     * Add a listener that is invoked when a client connects.
     *
     * <p>The listener receives the subscription, the client ID, and the connected client object.</p>
     *
     * @param listener The listener to add
     */
    public void addConnectListener(Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> listener)
    {
        synchronized (connect_listeners)
        {
            connect_listeners.add(listener);
        }
    }

    /**
     * Remove a listener previously added with {@link #addConnectListener(Action3)}.
     *
     * @param listener The listener to remove
     */
    public void removeConnectListener(Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> listener)
    {
        synchronized (connect_listeners)
        {
            connect_listeners.remove(listener);
        }
    }

    /**
     * Add a listener that is invoked when a client disconnects.
     *
     * <p>The listener receives the subscription, the client ID, and the disconnected client object.</p>
     *
     * @param listener The listener to add
     */
    public void addDisconnectListener(Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> listener)
    {
        synchronized (disconnect_listeners)
        {
            disconnect_listeners.add(listener);
        }
    }

    /**
     * Remove a listener previously added with {@link #addDisconnectListener(Action3)}.
     *
     * @param listener The listener to remove
     */
    public void removeDisconnectListener(Action3<ServiceSubscription, ServiceSubscriptionClientID, Object> listener)
    {
        synchronized (disconnect_listeners)
        {
            disconnect_listeners.remove(listener);
        }
    }

    /**
     * Add a listener that is invoked when a client connection attempt fails.
     *
     * <p>Use to diagnose connection problems. The listener receives the subscription, the client ID, the candidate
     * URLs that were used for the connection attempt, and the exception that caused the failure.</p>
     *
     * @param listener The listener to add
     */
    public void addConnectFailedListener(
        Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException> listener)
    {
        synchronized (connect_failed_listeners)
        {
            connect_failed_listeners.add(listener);
        }
    }

    /**
     * Remove a listener previously added with {@link #addConnectFailedListener(Action4)}.
     *
     * @param listener The listener to remove
     */
    public void removeConnectFailedListener(
        Action4<ServiceSubscription, ServiceSubscriptionClientID, String[], RuntimeException> listener)
    {
        synchronized (connect_failed_listeners)
        {
            connect_failed_listeners.remove(listener);
        }
    }

    /**
     * Creates a wire subscription for a wire member of the root object.
     *
     * <p>Same as {@link #subscribeWire(String, String)} with an empty service path.</p>
     *
     * @param <T> The type of the wire value. This must be specified since the subscription does not know the wire
     *     value type
     * @param wire_name The member name of the wire
     * @return The wire subscription
     */
    public <T> WireSubscription<T> subscribeWire(String wire_name)
    {
        return subscribeWire(wire_name, null);
    }

    /**
     * Creates a wire subscription.
     *
     * <p>Wire subscriptions aggregate the value received from the connected services. They can also act as a
     * "reverse broadcaster" to send values to clients. See {@link WireSubscription}.</p>
     *
     * <p>The service path may be an empty string or {@code null} to use the root object in the service. The first
     * level of the service path may be "*" to match any service name. For instance, the service path
     * {@code "*.sub_obj"} will match any service name, and use the {@code sub_obj} objref.</p>
     *
     * @param <T> The type of the wire value. This must be specified since the subscription does not know the wire
     *     value type
     * @param wire_name The member name of the wire
     * @param service_path The service path of the object owning the wire member. Use an empty string or
     *     {@code null} for the root object
     * @return The wire subscription
     */
    public <T> WireSubscription<T> subscribeWire(String wire_name, String service_path)
    {
        if (service_path == null)
        {
            service_path = "";
        }
        WrappedWireSubscription s1 = _subscription.subscribeWire(wire_name, service_path);
        return new WireSubscription<T>(s1);
    }

    /**
     * Creates a pipe subscription for a pipe member of the root object.
     *
     * <p>Same as {@link #subscribePipe(String, String, int)} with an empty service path and unlimited backlog.</p>
     *
     * @param <T> The type of the pipe packets. This must be specified since the subscription does not know the pipe
     *     packet type
     * @param pipe_name The member name of the pipe
     * @return The pipe subscription
     */
    public <T> PipeSubscription<T> subscribePipe(String pipe_name)
    {
        return subscribePipe(pipe_name, null, -1);
    }

    /**
     * Creates a pipe subscription with unlimited backlog.
     *
     * <p>Same as {@link #subscribePipe(String, String, int)} with {@code max_backlog} set to -1.</p>
     *
     * @param <T> The type of the pipe packets. This must be specified since the subscription does not know the pipe
     *     packet type
     * @param pipe_name The member name of the pipe
     * @param service_path The service path of the object owning the pipe member. Use an empty string or
     *     {@code null} for the root object
     * @return The pipe subscription
     */
    public <T> PipeSubscription<T> subscribePipe(String pipe_name, String service_path)
    {
        return subscribePipe(pipe_name, service_path, -1);
    }

    /**
     * Creates a pipe subscription.
     *
     * <p>Pipe subscriptions aggregate the packets received from the connected services. They can also act as a
     * "reverse broadcaster" to send packets to clients. See {@link PipeSubscription}.</p>
     *
     * <p>The service path may be an empty string or {@code null} to use the root object in the service. The first
     * level of the service path may be "*" to match any service name. For instance, the service path
     * {@code "*.sub_obj"} will match any service name, and use the {@code sub_obj} objref.</p>
     *
     * @param <T> The type of the pipe packets. This must be specified since the subscription does not know the pipe
     *     packet type
     * @param pipe_name The member name of the pipe
     * @param service_path The service path of the object owning the pipe member. Use an empty string or
     *     {@code null} for the root object
     * @param max_backlog The maximum number of packets to store in the receive queue, or -1 for unlimited
     * @return The pipe subscription
     */
    public <T> PipeSubscription<T> subscribePipe(String pipe_name, String service_path, int max_backlog)
    {
        if (service_path == null)
        {
            service_path = "";
        }
        WrappedPipeSubscription s1 = _subscription.subscribePipe(pipe_name, service_path, max_backlog);
        return new PipeSubscription<T>(s1);
    }

    /**
     * Creates a sub object subscription.
     *
     * <p>Same as {@link #subscribeSubObject(String, String)} without specifying an object type.</p>
     *
     * @param servicepath The service path of the object
     * @return The sub object subscription
     */
    public SubObjectSubscription subscribeSubObject(String servicepath)
    {
        return subscribeSubObject(servicepath, null);
    }

    /**
     * Creates a sub object subscription.
     *
     * <p>Sub objects are objects within a service that are not the root object. Sub objects are typically referenced
     * using {@code objref} members, however they can also be referenced using a service path. The
     * {@link SubObjectSubscription} class is used to automatically access sub objects of the default client.</p>
     *
     * <p>The service path is broken up into segments using periods. See the Robot Raconteur documentation for more
     * information. The first level of the service path may be "*" to match any service name. For instance, the
     * service path {@code "*.sub_obj"} will match any service name, and use the {@code sub_obj} objref.</p>
     *
     * @param servicepath The service path of the object
     * @param objecttype Optional object type to use for the sub object, or {@code null}
     * @return The sub object subscription
     */
    public SubObjectSubscription subscribeSubObject(String servicepath, String objecttype)
    {
        if (objecttype == null)
        {
            objecttype = "";
        }

        WrappedSubObjectSubscription s = _subscription.subscribeSubObject(servicepath, objecttype);
        return new SubObjectSubscription(this, s);
    }

    /**
     * Get the "default client" connection.
     *
     * <p>The "default client" is the "first" client returned from the connected clients map. This is effectively
     * arbitrary, and is only useful if only a single client connection is expected. This is normally true for
     * {@code RobotRaconteurNode.subscribeService()}.</p>
     *
     * <p>Clients using {@code getDefaultClient()} should not store a reference to the client. They should instead
     * call {@code getDefaultClient()} right before using the client to make sure the most recent connection is being
     * used. If possible, {@link #subscribePipe(String, String, int)} or {@link #subscribeWire(String, String)} should
     * be used so the lifecycle of pipes and wires can be managed automatically.</p>
     *
     * <p>An exception is thrown if no client is connected.</p>
     *
     * @param <T> The expected client type
     * @return The client connection
     */
    public <T> T getDefaultClient()
    {
        WrappedServiceStub s = _subscription.getDefaultClient();
        return (T)getClientStub(s);
    }

    /**
     * Get the "default client" connection, waiting with no timeout if not connected.
     *
     * <p>Same as {@link #getDefaultClientWait(int)} with an infinite timeout.</p>
     *
     * @param <T> The expected client type
     * @return The client connection
     */
    public <T> T getDefaultClientWait()
    {
        return getDefaultClientWait(-1);
    }

    /**
     * Get the "default client" connection, waiting with timeout if not connected.
     *
     * <p>The "default client" is the "first" client returned from the connected clients map. This is effectively
     * arbitrary, and is only useful if only a single client connection is expected. This is normally true for
     * {@code RobotRaconteurNode.subscribeService()}.</p>
     *
     * <p>Clients using the default client should not store a reference to the client. They should instead call
     * {@link #getDefaultClient()} right before using the client to make sure the most recent connection is being
     * used. If possible, {@link #subscribePipe(String, String, int)} or {@link #subscribeWire(String, String)} should
     * be used so the lifecycle of pipes and wires can be managed automatically.</p>
     *
     * @param <T> The expected client type
     * @param timeout Timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) for no timeout
     * @return The client connection
     */
    public <T> T getDefaultClientWait(int timeout)
    {
        WrappedServiceStub s = _subscription.getDefaultClientWait(timeout);
        return (T)getClientStub(s);
    }

    /**
     * Asynchronously get the "default client", with a timeout.
     *
     * <p>Same as {@link #getDefaultClientWait(int)}, but returns asynchronously. The handler is invoked with the
     * client object and {@code null} on success, or {@code null} and the exception on failure.</p>
     *
     * @param handler The handler to invoke on completion
     * @param timeout Timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) for no timeout
     */
    public void asyncGetDefaultClient(Action2<Object, RuntimeException> handler, int timeout)
    {
        AsyncStubReturnDirectorImpl<Object> h = new AsyncStubReturnDirectorImpl<Object>(handler);
        int id1 = RRObjectHeap.addObject(h);
        _subscription.asyncGetDefaultClient(timeout, h, id1);
    }

    /**
     * Asynchronously get the "default client", with no timeout.
     *
     * <p>Same as {@link #asyncGetDefaultClient(Action2, int)} with an infinite timeout.</p>
     *
     * @param handler The handler to invoke on completion
     */
    public void asyncGetDefaultClient(Action2<Object, RuntimeException> handler)
    {
        asyncGetDefaultClient(handler, -1);
    }

    /**
     * Get the service connection URL.
     *
     * <p>Returns the service connection URL. Only valid when the subscription was created using
     * {@code RobotRaconteurNode.subscribeService()}. Will throw an exception if the subscription was created using
     * {@code RobotRaconteurNode.subscribeServiceByType()}.</p>
     *
     * @return The candidate service connection URLs
     */
    public String[] getServiceURL()
    {
        vectorstring in = _subscription.getServiceURL();
        String[] o = new String[(int)in.size()];
        for (int i = 0; i < o.length; i++)
        {
            o[i] = in.get(i);
        }
        return o;
    }

    /**
     * Update the service connection URL.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} with a single URL, no
     * credentials, no object type, and without closing existing connections.</p>
     *
     * @param url The new URL to use to connect to the service
     */
    public void updateServiceURL(String url)
    {
        updateServiceURL(url, null, null, null, false);
    }

    /**
     * Update the service connection URL and credentials.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} with a single URL, no object type,
     * and without closing existing connections.</p>
     *
     * @param url The new URL to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     */
    public void updateServiceURL(String url, String username, Map<String, Object> credentials)
    {
        updateServiceURL(url, username, credentials, null, false);
    }

    /**
     * Update the service connection URL, credentials and object type.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} with a single URL and without
     * closing existing connections.</p>
     *
     * @param url The new URL to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     * @param objecttype The desired root object proxy type, or {@code null}. Optional but highly recommended.
     */
    public void updateServiceURL(String url, String username, Map<String, Object> credentials, String objecttype)
    {
        updateServiceURL(url, username, credentials, objecttype, false);
    }

    /**
     * Update the service connection URL.
     *
     * <p>Updates the URL used to connect to the service. If {@code close_connected} is true, existing connections
     * will be closed. If false, existing connections will not be closed.</p>
     *
     * @param url The new URL to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     * @param objecttype The desired root object proxy type, or {@code null}. Optional but highly recommended.
     * @param close_connected If true, close existing connections
     */
    public void updateServiceURL(String url, String username, Map<String, Object> credentials, String objecttype,
                                 boolean close_connected)
    {
        updateServiceURL(new String[] {url}, username, credentials, objecttype, close_connected);
    }

    /**
     * Update the service connection URLs.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} with no credentials, no object
     * type, and without closing existing connections.</p>
     *
     * @param url The new candidate URLs to use to connect to the service
     */
    public void updateServiceURL(String[] url)
    {
        updateServiceURL(url, null, null, null, false);
    }

    /**
     * Update the service connection URLs and credentials.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} with no object type, and without
     * closing existing connections.</p>
     *
     * @param url The new candidate URLs to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     */
    public void updateServiceURL(String[] url, String username, Map<String, Object> credentials)
    {
        updateServiceURL(url, username, credentials, null, false);
    }

    /**
     * Update the service connection URLs, credentials and object type.
     *
     * <p>Same as {@link #updateServiceURL(String[], String, Map, String, boolean)} without closing existing
     * connections.</p>
     *
     * @param url The new candidate URLs to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     * @param objecttype The desired root object proxy type, or {@code null}. Optional but highly recommended.
     */
    public void updateServiceURL(String[] url, String username, Map<String, Object> credentials, String objecttype)
    {
        updateServiceURL(url, username, credentials, objecttype, false);
    }

    /**
     * Update the service connection URLs.
     *
     * <p>Updates the URLs used to connect to the service. If {@code close_connected} is true, existing connections
     * will be closed. If false, existing connections will not be closed.</p>
     *
     * @param url The new candidate URLs to use to connect to the service
     * @param username The new username, or {@code null}
     * @param credentials The new credentials, or {@code null}
     * @param objecttype The desired root object proxy type, or {@code null}. Optional but highly recommended.
     * @param close_connected If true, close existing connections
     */
    public final void updateServiceURL(String[] url, String username, Map<String, Object> credentials,
                                       String objecttype, boolean close_connected)
    {
        MessageElementData credentials2 = null;
        try
        {
            if (username == null)
            {
                username = "";
            }
            if (credentials != null)
            {
                credentials2 = (MessageElementData)RobotRaconteurNode.s().packVarType(credentials);
            }

            if (objecttype == null)
                objecttype = "";

            vectorstring url1 = new vectorstring();
            for (int i = 0; i < url.length; i++)
            {
                url1.add(url[i]);
            }
            _subscription.updateServiceURL(url1, username, credentials2, objecttype, close_connected);
        }
        finally
        {
            if (credentials2 != null)
                credentials2.delete();
        }
    }
}
