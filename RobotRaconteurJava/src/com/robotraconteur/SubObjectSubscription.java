package com.robotraconteur;

/**
 * Subscription for sub objects of the default client.
 *
 * <p>{@code SubObjectSubscription} is used to access sub objects of the default client. Sub objects are objects
 * within a service that are not the root object. Sub objects are typically referenced using {@code objref} members,
 * however they can also be referenced using a service path. The {@code SubObjectSubscription} class is used to
 * automatically access sub objects of the default client.</p>
 *
 * <p>Use {@link ServiceSubscription#subscribeSubObject(String, String)} to create a
 * {@code SubObjectSubscription}.</p>
 *
 * <p>This class should not be used to access {@code pipe} or {@code wire} members. Use
 * {@link ServiceSubscription#subscribePipe(String, String, int)} and
 * {@link ServiceSubscription#subscribeWire(String, String)} to access pipe and wire members.</p>
 */
public class SubObjectSubscription
{
    WrappedSubObjectSubscription _subscription;
    ServiceSubscription _parent;

    /**
     * Construct a sub object subscription.
     *
     * <p>This constructor is used internally. Use {@link ServiceSubscription#subscribeSubObject(String, String)}
     * instead.</p>
     *
     * @param parent The parent service subscription
     * @param subscription The underlying native subscription
     */
    public SubObjectSubscription(ServiceSubscription parent, WrappedSubObjectSubscription subscription)
    {
        _subscription = subscription;
        _parent = parent;
    }

    /**
     * Closes the sub object subscription.
     *
     * <p>Sub object subscriptions are automatically closed when the parent {@link ServiceSubscription} is closed or
     * when the node is shut down.</p>
     */
    public void close()
    {
        _subscription.close();
    }

    /**
     * Get the "default client" sub object.
     *
     * <p>The sub object is retrieved from the default client. The default client is the first client that connected
     * to the service. If no clients are currently connected, an exception is thrown.</p>
     *
     * <p>Clients using {@code getDefaultClient()} should not store a reference to the client. Call
     * {@code getDefaultClient()} each time the client is needed.</p>
     *
     * @param <T> The expected sub object type
     * @return The sub object
     */
    public <T> T getDefaultClient()
    {
        WrappedServiceStub s = _subscription.getDefaultClient();
        return (T)_parent.getClientStub(s);
    }

    /**
     * Get the "default client" sub object, waiting with no timeout.
     *
     * <p>Same as {@link #getDefaultClientWait(int)} with an infinite timeout.</p>
     *
     * @param <T> The expected sub object type
     * @return The sub object
     */
    public <T> T getDefaultClientWait()
    {
        return getDefaultClientWait(-1);
    }

    /**
     * Get the "default client" sub object, waiting with a timeout.
     *
     * <p>The sub object is retrieved from the default client. The default client is the first client that connected
     * to the service.</p>
     *
     * <p>Clients using the default client should not store a reference to the client. Call
     * {@link #getDefaultClient()} each time the client is needed.</p>
     *
     * <p>This function blocks the current thread until the client is retrieved or the timeout is reached.</p>
     *
     * @param <T> The expected sub object type
     * @param timeout The timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) for no
     *     timeout
     * @return The sub object
     */
    public <T> T getDefaultClientWait(int timeout)
    {
        WrappedServiceStub s = _subscription.getDefaultClientWait(timeout);
        return (T)_parent.getClientStub(s);
    }

    /**
     * Asynchronously get the "default client" sub object, with a timeout.
     *
     * <p>Asynchronous version of {@link #getDefaultClientWait(int)}. The handler is invoked with the sub object and
     * {@code null} on success, or {@code null} and the exception on failure.</p>
     *
     * @param handler The handler to invoke on completion
     * @param timeout The timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) for no
     *     timeout
     */
    public void asyncGetDefaultClient(Action2<Object, RuntimeException> handler, int timeout)
    {
        AsyncStubReturnDirectorImpl<Object> h = new AsyncStubReturnDirectorImpl<Object>(handler);
        int id1 = RRObjectHeap.addObject(h);
        _subscription.asyncGetDefaultClient(timeout, h, id1);
    }

    /**
     * Asynchronously get the "default client" sub object, with no timeout.
     *
     * <p>Same as {@link #asyncGetDefaultClient(Action2, int)} with an infinite timeout.</p>
     *
     * @param handler The handler to invoke on completion
     */
    public void asyncGetDefaultClient(Action2<Object, RuntimeException> handler)
    {
        asyncGetDefaultClient(handler, -1);
    }
}
