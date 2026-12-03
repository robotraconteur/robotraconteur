package com.robotraconteur;

/**
 * Client side implementation of the {@code callback} member type.
 *
 * <p>This is the client-side implementation returned by the generated client stub. Use
 * {@link #setFunction(Object)} to configure the function that the service will call. See
 * {@link Callback} for more information.</p>
 *
 * @param <T> the type of the callback function
 */
public class CallbackClient<T> extends Callback<T>
{
    /**
     * Internal use only; called by generated code.
     *
     * @param name the member name of the callback
     */
    public CallbackClient(String name)
    {
        super(name);
    }

    private T function = null;
    /**
     * Get the currently configured callback function.
     *
     * @return the callback function, or {@code null} if not set
     */
    @Override public T getFunction()
    {
        return function;
    }
    /**
     * Set the callback function.
     *
     * <p>The callback function set will be made available to be called by the service using a
     * function proxy.</p>
     *
     * @param value the callback function
     */
    @Override public void setFunction(T value)
    {
        function = value;
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public override T GetClientFunction(uint e)
    /**
     * Not valid on the client side.
     *
     * @param e the endpoint of the client connection
     * @return never returns normally
     * @throws UnsupportedOperationException always
     */
    @Override public T getClientFunction(long e)
    {
        throw new UnsupportedOperationException("Invalid for client side of callback");
    }
}
