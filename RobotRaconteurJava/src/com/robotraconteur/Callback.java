package com.robotraconteur;

/**
 * {@code callback} member type interface.
 *
 * <p>The Callback class implements the {@code callback} member type. Callbacks are declared in
 * service definition files using the {@code callback} keyword within object declarations. They
 * provide functionality similar to the {@code function} member, but the direction is reversed,
 * allowing the service to call a function on a specified client. The desired client is specified
 * using the Robot Raconteur endpoint identifier. Clients must configure the callback to use using
 * {@link #setFunction(Object)}.</p>
 *
 * <p>On the client side, the client specifies a function for the callback using
 * {@link #setFunction(Object)}. On the service side, {@link #getClientFunction(long)} is used to
 * retrieve the proxy function to call a client callback.</p>
 *
 * <p>This class is instantiated by the node. It should not be instantiated by the user. Clients
 * receive a {@link CallbackClient} from the generated client stub, and services receive a
 * {@link CallbackServer} through the generated skeleton.</p>
 *
 * @param <T> the type of the callback function, an {@code Action*} or {@code Func*} interface
 *        determined by the generated code
 */
public abstract class Callback<T>
{

    /**
     * The member name of the callback.
     */
    protected String m_MemberName;

    /**
     * Internal use only; called by generated code.
     *
     * @param name the member name of the callback
     */
    public Callback(String name)
    {
        m_MemberName = name;
    }

    /**
     * Get the currently configured callback function on the client side.
     *
     * @return the callback function, or {@code null} if not set
     */
    public abstract T getFunction();
    /**
     * Set the callback function on the client side.
     *
     * <p>The callback function set will be made available to be called by the service using a
     * function proxy.</p>
     *
     * @param value the callback function
     */
    public abstract void setFunction(T value);

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public abstract T GetClientFunction(uint e);
    /**
     * Get the proxy function to call the callback for the specified client on the service side.
     *
     * <p>This function returns a proxy to the callback on a specified client. The proxy operates as
     * a reverse function, sending parameters, executing the callback, and receiving the
     * results.</p>
     *
     * <p>Because services can have multiple clients, it is necessary to specify which client to
     * call. This is done by passing the endpoint of the client connection to the endpoint
     * parameter.</p>
     *
     * <p>The endpoint of a client can be determined using
     * {@code ServerEndpoint.getCurrentEndpoint()} during a {@code function} or {@code property}
     * member call. The service can store this value, and use it to retrieve the callback proxy.</p>
     *
     * @param e the endpoint of the client connection
     * @return the callback proxy function
     */
    public abstract T getClientFunction(long e);
}
