package com.robotraconteur;

/**
 * Service side implementation of the {@code callback} member type.
 *
 * <p>This class is instantiated by the generated service skeleton. Use
 * {@link #getClientFunction(long)} to retrieve a proxy function that calls the callback on a
 * specific client. See {@link Callback} for more information.</p>
 *
 * @param <T> the type of the callback function
 */
public class CallbackServer<T> extends Callback<T>
{
    private ServiceSkel skel;

    /**
     * Internal use only; called by generated code.
     *
     * @param name the member name of the callback
     * @param skel the service skeleton that owns the callback
     */
    public CallbackServer(String name, ServiceSkel skel)
    {
        super(name);
        this.skel = skel;
    }

    /**
     * Not valid on the service side.
     *
     * @return never returns normally
     * @throws UnsupportedOperationException always
     */
    @Override public T getFunction()
    {
        throw new UnsupportedOperationException("Invalid for server side of callback");
    }
    /**
     * Not valid on the service side.
     *
     * @param value ignored
     * @throws UnsupportedOperationException always
     */
    @Override public void setFunction(T value)
    {
        throw new UnsupportedOperationException("Invalid for server side of callback");
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public override T GetClientFunction(uint e)
    /**
     * Get the proxy function to call the callback for the specified client.
     *
     * <p>This function returns a proxy to the callback on a specified client. The proxy operates as
     * a reverse function, sending parameters, executing the callback, and receiving the
     * results.</p>
     *
     * <p>The endpoint of a client can be determined using
     * {@code ServerEndpoint.getCurrentEndpoint()} during a {@code function} or {@code property}
     * member call.</p>
     *
     * @param e the endpoint of the client connection
     * @return the callback proxy function
     */
    @Override public T getClientFunction(long e)
    {
        return (T)skel.getCallbackFunction(e, m_MemberName);
    }
}
