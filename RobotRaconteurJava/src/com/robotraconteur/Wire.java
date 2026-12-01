package com.robotraconteur;

import java.util.Enumeration;
import java.util.Vector;

/**
 * {@code wire} member type interface.
 *
 * <p>The Wire class implements the {@code wire} member type. Wires are declared in service
 * definition files using the {@code wire} keyword within object declarations. Wires provide "most
 * recent" value streaming between clients and services. They work by creating "connection" pairs
 * between the client and service. The wire streams the current value between the wire connection
 * pairs using packets. Wires are unreliable; only the most recent value is of interest, and any
 * older values will be dropped. Wire connections have an InValue and an OutValue. Users set the
 * OutValue on the connection. The new OutValue is transmitted to the peer wire connection, and
 * becomes the peer's InValue. The peer can then read the InValue. The client and service have their
 * own InValue and OutValue, meaning that each direction, client to service or service to client,
 * has its own value.</p>
 *
 * <p>Wire connections are created using {@link #connect()} or {@link #asyncConnect(Action2, int)}.
 * Services receive incoming connection requests through a callback function. This callback is
 * configured using {@link #setWireConnectCallback(Action2)}. Services may also use the
 * {@link WireBroadcaster} class or {@link WireUnicastReceiver} class to automate managing wire
 * connection lifecycles. {@link WireBroadcaster} is used to send values to all connected clients.
 * {@link WireUnicastReceiver} is used to receive the value from the most recent wire connection.
 * See {@link WireConnection} for details on sending and receiving streaming values.</p>
 *
 * <p>Wire clients may also optionally "peek" and "poke" the wire without forming a streaming
 * connection. This is useful if the client needs to read the InValue or set the OutValue
 * instantaneously, but does not need continuous updating. {@link #peekInValue()} or
 * {@link #asyncPeekInValue(Action3, int)} will retrieve the client's current InValue.
 * {@link #pokeOutValue(Object)} or {@link #asyncPokeOutValue(Object, Action1, int)} will send a new
 * client OutValue to the service. {@link #peekOutValue()} or
 * {@link #asyncPeekOutValue(Action3, int)} will retrieve the last client OutValue received by the
 * service.</p>
 *
 * <p>"Peek" and "poke" operations initiated by the client are received on the service using
 * callbacks. Use {@link #setPeekInValueCallback(Func1)}, {@link #setPeekOutValueCallback(Func1)}
 * and {@link #setPokeOutValueCallback(Action3)} to configure the callbacks to handle these
 * requests. {@link WireBroadcaster} and {@link WireUnicastReceiver} configure these callbacks
 * automatically, so the user does not need to configure the callbacks when these classes are
 * used.</p>
 *
 * <p>Wires can be declared {@code readonly} or {@code writeonly}. If neither is specified, the wire
 * is assumed to be full duplex. {@code readonly} wires may only send values from service to client,
 * ie OutValue on service side and InValue on client side. {@code writeonly} wires may only send
 * values from client to service, ie OutValue on client side and InValue on service side. Use
 * {@link #getDirection()} to determine the direction of the wire.</p>
 *
 * <p>Unlike pipes, wire connections are not indexed, so only one connection pair can be created per
 * client connection.</p>
 *
 * <p>{@link WireBroadcaster} or {@link WireUnicastReceiver} are typically used to simplify using
 * wires. See {@link WireBroadcaster} and {@link WireUnicastReceiver} for more information.</p>
 *
 * <p>This class is instantiated by the node. It should not be instantiated by the user. Clients
 * access wires through the generated client stub, and services receive them through the generated
 * skeleton, for example by implementing a {@code set_} method for the wire member.</p>
 *
 * @param <T> the value data type
 */
public class Wire<T>
{
    Object innerwire;

    private String m_Membername;
    private MemberDefinition_Direction direction;

    /**
     * Get the member name of the wire.
     *
     * @return the member name
     */
    public final String getMemberName()
    {
        return this.m_Membername;
    }

    /**
     * Get the direction of the wire.
     *
     * <p>Wires may be declared {@code readonly} or {@code writeonly} in the service definition
     * file. (If neither is specified, the wire is assumed to be full duplex.) {@code readonly}
     * wires may only send out values from service to client. {@code writeonly} wires may only send
     * out values from client to service.</p>
     *
     * @return the wire direction
     */
    public final MemberDefinition_Direction getDirection()
    {
        return this.direction;
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerwire the wrapped client wire
     */
    public Wire(WrappedWireClient innerwire)
    {

        this.innerwire = innerwire;
        m_Membername = innerwire.getMemberName();
        direction = innerwire.direction();
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerwire the wrapped service wire
     */
    public Wire(WrappedWireServer innerwire)
    {
        this.innerwire = innerwire;
        m_Membername = innerwire.getMemberName();
        direction = innerwire.direction();
    }

    /**
     * Called by the garbage collector. Internal use only.
     *
     * @throws Throwable if finalization fails
     */
    protected void finalize() throws Throwable
    {
        if (innerwire instanceof WrappedWireServer)
        {}
    }

    /**
     * Connect the wire.
     *
     * <p>Creates a connection between the wire, returning the client connection. Used to create a
     * "most recent" value streaming connection to the service.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * <p>Note: If a streaming connection is not required, use {@link #peekInValue()},
     * {@link #peekOutValue()} or {@link #pokeOutValue(Object)} instead of creating a
     * connection.</p>
     *
     * @return the wire connection
     */
    public final WireConnection connect()
    {
        return new WireConnection(((WrappedWireClient)innerwire).connect());
    }

    /**
     * Asynchronously connect the wire with no timeout.
     *
     * <p>Same as {@link #asyncConnect(Action2, int)} with a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param handler a handler function to receive the connected wire connection, or an exception if
     *        the operation failed
     */
    public final void asyncConnect(Action2<WireConnection, RuntimeException> handler)
    {
        asyncConnect(handler, -1);
    }

    /**
     * Asynchronously connect the wire.
     *
     * <p>Same as {@link #connect()}, but async. The handler is invoked with the connected
     * {@link WireConnection} and {@code null}, or with {@code null} and the exception on
     * failure.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param handler a handler function to receive the connected wire connection, or an exception if
     *        the operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncConnect(Action2<WireConnection, RuntimeException> handler, int timeout)
    {
        AsyncConnectDirectorImpl h = new AsyncConnectDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
        ((WrappedWireClient)innerwire).asyncConnect(timeout, h, id);
    }

    private Action2<Wire<T>, Wire<T>.WireConnection> connect_callback = null;

    /**
     * Not supported; the wire connect callback is write-only.
     *
     * @return never returns normally
     * @throws RuntimeException always
     */
    public final Action2<Wire<T>, Wire<T>.WireConnection> getWireConnectCallback()
    {
        throw new RuntimeException("Read only property");
    }
    /**
     * Set the wire connected callback function.
     *
     * <p>Callback function invoked when a client attempts to connect the wire. The callback will
     * receive the wire and the incoming wire connection as parameters. The service must maintain a
     * reference to the wire connection, but the wire will retain ownership of the wire connection
     * until it is closed.</p>
     *
     * <p>The callback may throw an exception to reject the incoming connect request.</p>
     *
     * <p>Note: The connect callback is configured automatically by {@link WireBroadcaster} or
     * {@link WireUnicastReceiver}.</p>
     *
     * <p>Only valid for services. Will throw an exception on the client side.</p>
     *
     * @param value the callback function, receiving the wire and the new wire connection
     */
    public final void setWireConnectCallback(Action2<Wire<T>, Wire<T>.WireConnection> value)
    {
        connectdirectorclass c = new connectdirectorclass(this, value);
        int id = RRObjectHeap.addObject(c);
        ((WrappedWireServer)this.innerwire).setWrappedWireConnectCallback(c, id);
    }

    class peekdirectorclass extends AsyncWirePeekReturnDirector
    {
        Action3<T, TimeSpec, RuntimeException> handler_func;

        public peekdirectorclass(Action3<T, TimeSpec, RuntimeException> handler)
        {
            this.handler_func = handler;
        }

        @Override public void handler(MessageElement m, TimeSpec ts, HandlerErrorInfo error)
        {
            if (error.getError_code() != 0)
            {

                this.handler_func.action(null, null, RobotRaconteurExceptionUtil.errorInfoToException(error));

                return;
            }

            Object data;
            try
            {
                data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
            }
            catch (RuntimeException e)
            {
                // An unpack error must complete the call, not escape the director
                this.handler_func.action(null, null, e);
                return;
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
            handler_func.action((T)data, ts, null);
        }
    }

    /**
     * Peek the current InValue.
     *
     * <p>Peeks the current InValue using a "request" instead of a streaming value. Use if only the
     * instantaneous value is required.</p>
     *
     * <p>Peek and poke are similar to {@code property} members. Unlike streaming, peek and poke are
     * reliable operations.</p>
     *
     * <p>Throws {@code ValueNotSetException} if the InValue is not valid.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @return the current InValue
     */
    public final T peekInValue()
    {
        TimeSpec ts = new TimeSpec();
        MessageElement m = ((WrappedWireClient)this.innerwire).peekInValue(ts);
        Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
        return (T)data;
    }

    /**
     * Peek the current OutValue.
     *
     * <p>Peeks the current OutValue using a "request" instead of a streaming value. Use if only the
     * instantaneous value is required.</p>
     *
     * <p>Peek and poke are similar to {@code property} members. Unlike streaming, peek and poke are
     * reliable operations.</p>
     *
     * <p>Throws {@code ValueNotSetException} if the OutValue is not valid.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @return the current OutValue
     */
    public final T peekOutValue()
    {
        TimeSpec ts = new TimeSpec();
        MessageElement m = ((WrappedWireClient)this.innerwire).peekOutValue(ts);
        Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
        return (T)data;
    }

    /**
     * Poke the OutValue.
     *
     * <p>Pokes the OutValue using a "request" instead of a streaming value. Use to update the
     * OutValue if the value is updated infrequently.</p>
     *
     * <p>Peek and poke are similar to {@code property} members. Unlike streaming, peek and poke are
     * reliable operations.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param value the new OutValue
     */
    public final void pokeOutValue(T value)
    {
        MessageElement m = null;
        try
        {
            m = MessageElementUtil.newMessageElementDispose("value", RobotRaconteurNode.s().packVarType(value));
            ((WrappedWireClient)this.innerwire).pokeOutValue(m);
        }
        finally
        {
            if (m != null)
                m.delete();
        }
    }

    /**
     * Asynchronously peek the current InValue with no timeout.
     *
     * <p>Same as {@link #asyncPeekInValue(Action3, int)} with a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param handler a handler function receiving the value, its timestamp, and an exception if the
     *        operation failed
     */
    public final void asyncPeekInValue(Action3<T, TimeSpec, RuntimeException> handler)
    {
        asyncPeekInValue(handler, -1);
    }

    /**
     * Asynchronously peek the current InValue.
     *
     * <p>Same as {@link #peekInValue()}, but async. The handler receives the value, the value
     * timestamp and {@code null} on success, or {@code null}, {@code null} and the exception on
     * failure.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param handler a handler function receiving the value, its timestamp, and an exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncPeekInValue(Action3<T, TimeSpec, RuntimeException> handler, int timeout)
    {
        peekdirectorclass h = new peekdirectorclass(handler);
        int id = RRObjectHeap.addObject(h);
        ((WrappedWireClient)this.innerwire).asyncPeekInValue(timeout, h, id);
    }

    /**
     * Asynchronously peek the current OutValue with no timeout.
     *
     * <p>Same as {@link #asyncPeekOutValue(Action3, int)} with a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param handler a handler function receiving the value, its timestamp, and an exception if the
     *        operation failed
     */
    public final void asyncPeekOutValue(Action3<T, TimeSpec, RuntimeException> handler)
    {
        asyncPeekOutValue(handler, -1);
    }

    /**
     * Asynchronously peek the current OutValue.
     *
     * <p>Same as {@link #peekOutValue()}, but async. The handler receives the value, the value
     * timestamp and {@code null} on success, or {@code null}, {@code null} and the exception on
     * failure.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param handler a handler function receiving the value, its timestamp, and an exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncPeekOutValue(Action3<T, TimeSpec, RuntimeException> handler, int timeout)
    {
        peekdirectorclass h = new peekdirectorclass(handler);
        int id = RRObjectHeap.addObject(h);
        ((WrappedWireClient)this.innerwire).asyncPeekOutValue(timeout, h, id);
    }

    /**
     * Asynchronously poke the OutValue with no timeout.
     *
     * <p>Same as {@link #asyncPokeOutValue(Object, Action1, int)} with a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param value the new OutValue
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     */
    public final void asyncPokeOutValue(T value, Action1<RuntimeException> handler)
    {
        asyncPokeOutValue(value, handler, -1);
    }

    /**
     * Asynchronously poke the OutValue.
     *
     * <p>Same as {@link #pokeOutValue(Object)}, but async.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param value the new OutValue
     * @param handler a handler function receiving {@code null} on success, or the exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncPokeOutValue(T value, Action1<RuntimeException> handler, int timeout)
    {
        MessageElement m = null;
        try
        {
            m = MessageElementUtil.newMessageElementDispose("value", RobotRaconteurNode.s().packVarType(value));
            AsyncVoidReturnDirectorImpl h = new AsyncVoidReturnDirectorImpl(handler);
            int id = RRObjectHeap.addObject(h);
            ((WrappedWireClient)this.innerwire).asyncPokeOutValue(m, timeout, h, id);
        }
        finally
        {
            if (m != null)
                m.delete();
        }
    }

    /*public static interface WireConnectCallbackFunction<U>
    {
        void connect(Wire<U> wire, Wire<U>.WireConnection connection);
    }

    public static interface WireClosedCallbackFunction<U>
    {
        void closed(Wire<U>.WireConnection wire);
    }



    public static interface WireValueListener<U>
    {
        void valuechanged(Wire<U>.WireConnection connection, U value, TimeSpec time);
    }*/

    private class connectdirectorclass extends WrappedWireServerConnectDirector
    {
        private Wire<T> wire;
        private Action2<Wire<T>, Wire<T>.WireConnection> handler;

        public connectdirectorclass(Wire<T> wire, Action2<Wire<T>, Wire<T>.WireConnection> handler)
        {
            this.wire = wire;
            this.handler = handler;
        }

        @Override public void wireConnectCallback(WrappedWireConnection pipeendpoint)
        {
            try
            {
                handler.action(wire, new WireConnection(pipeendpoint));
            }
            catch (Exception e)
            {
                MessageEntry merr = new MessageEntry();
                RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
                RRDirectorExceptionHelper.setError(merr, RRDirectorExceptionHelper.exceptionToStackTraceString(e));
                merr.delete();
            }
        }
    }

    private class AsyncConnectDirectorImpl extends AsyncWireConnectionReturnDirector
    {
        Action2<WireConnection, RuntimeException> handler_func = null;

        public AsyncConnectDirectorImpl(Action2<WireConnection, RuntimeException> handler_func)
        {
            this.handler_func = handler_func;
        }

        public void handler(WrappedWireConnection m, HandlerErrorInfo error)
        {

            if (error.getError_code() != 0)
            {

                this.handler_func.action(null, RobotRaconteurExceptionUtil.errorInfoToException(error));

                return;
            }

            WireConnection e = null;

            try
            {
                e = new WireConnection(m);
            }
            catch (RuntimeException ee)
            {
                handler_func.action(null, ee);
                return;
            }

            handler_func.action(e, null);
        }
    }

    class peekcallbackclass extends WrappedWireServerPeekValueDirector
    {
        Func1<Long, T> cb;

        public peekcallbackclass(Func1<Long, T> cb)
        {
            this.cb = cb;
        }

        @Override public MessageElement peekValue(long ep)
        {
            T value = cb.func(ep);

            Object dat = RobotRaconteurNode.s().packVarType(value);
            MessageElement m = new MessageElement("value", dat);
            return m;
        }
    }

    class pokecallbackclass extends WrappedWireServerPokeValueDirector
    {
        Action3<T, TimeSpec, Long> cb;

        public pokecallbackclass(Action3<T, TimeSpec, Long> cb)
        {
            this.cb = cb;
        }

        @Override public void pokeValue(MessageElement el, TimeSpec ts, long ep)
        {
            try
            {
                T value = (T)RobotRaconteurNode.s().unpackVarType(el);
                this.cb.action(value, ts, ep);
            }
            finally
            {
                if (el != null)
                    el.delete();
            }
        }
    }

    /**
     * Not supported; the PeekInValue callback is write-only.
     *
     * @return never returns normally
     * @throws RuntimeException always
     */
    public final Func1<Long, T> getPeekInValueCallback()
    {
        throw new RuntimeException("Read only property");
    }

    /**
     * Not supported; the PeekOutValue callback is write-only.
     *
     * @return never returns normally
     * @throws RuntimeException always
     */
    public final Func1<Long, T> getPeekOutValueCallback()
    {
        throw new RuntimeException("Read only property");
    }

    /**
     * Not supported; the PokeOutValue callback is write-only.
     *
     * @return never returns normally
     * @throws RuntimeException always
     */
    public final Action3<Long, T, TimeSpec> getPokeOutValueCallback()
    {
        throw new RuntimeException("Read only property");
    }

    /**
     * Set the PeekInValue callback function.
     *
     * <p>Peek and poke operations are used when a streaming connection of the most recent value is
     * not required. Clients initiate peek and poke operations using {@link #peekInValue()},
     * {@link #peekOutValue()}, {@link #pokeOutValue(Object)}, or their asynchronous equivalents.
     * Services receive the peek and poke requests through callbacks.</p>
     *
     * <p>This configures the service callback for {@link #peekInValue()} requests. The function
     * receives the client endpoint ID, and returns the current InValue.</p>
     *
     * <p>Note: The callback is configured automatically by {@link WireBroadcaster} or
     * {@link WireUnicastReceiver}.</p>
     *
     * <p>Only valid for services. Will throw an exception on the client side.</p>
     *
     * @param cb the callback function, receiving the client endpoint ID and returning the InValue
     */
    public final void setPeekInValueCallback(Func1<Long, T> cb)
    {
        peekcallbackclass c = new peekcallbackclass(cb);
        int id = RRObjectHeap.addObject(c);
        ((WrappedWireServer)innerwire).setPeekInValueCallback(c, id);
    }

    /**
     * Set the PeekOutValue callback function.
     *
     * <p>Peek and poke operations are used when a streaming connection of the most recent value is
     * not required. Clients initiate peek and poke operations using {@link #peekInValue()},
     * {@link #peekOutValue()}, {@link #pokeOutValue(Object)}, or their asynchronous equivalents.
     * Services receive the peek and poke requests through callbacks.</p>
     *
     * <p>This configures the service callback for {@link #peekOutValue()} requests. The function
     * receives the client endpoint ID, and returns the current OutValue.</p>
     *
     * <p>Note: The callback is configured automatically by {@link WireBroadcaster} or
     * {@link WireUnicastReceiver}.</p>
     *
     * <p>Only valid for services. Will throw an exception on the client side.</p>
     *
     * @param cb the callback function, receiving the client endpoint ID and returning the OutValue
     */
    public final void setPeekOutValueCallback(Func1<Long, T> cb)
    {
        peekcallbackclass c = new peekcallbackclass(cb);
        int id = RRObjectHeap.addObject(c);
        ((WrappedWireServer)innerwire).setPeekOutValueCallback(c, id);
    }

    /**
     * Set the PokeOutValue callback function.
     *
     * <p>Peek and poke operations are used when a streaming connection of the most recent value is
     * not required. Clients initiate peek and poke operations using {@link #peekInValue()},
     * {@link #peekOutValue()}, {@link #pokeOutValue(Object)}, or their asynchronous equivalents.
     * Services receive the peek and poke requests through callbacks.</p>
     *
     * <p>This configures the service callback for {@link #pokeOutValue(Object)} requests. The
     * function receives the new OutValue, the new OutValue timestamp in the client's clock, and the
     * client endpoint ID.</p>
     *
     * <p>Note: The callback is configured automatically by {@link WireBroadcaster} or
     * {@link WireUnicastReceiver}.</p>
     *
     * <p>Only valid for services. Will throw an exception on the client side.</p>
     *
     * @param cb the callback function, receiving the value, the timestamp and the client endpoint ID
     */
    public final void setPokeOutValueCallback(Action3<T, TimeSpec, Long> cb)
    {
        pokecallbackclass c = new pokecallbackclass(cb);
        int id = RRObjectHeap.addObject(c);
        ((WrappedWireServer)innerwire).setPokeOutValueCallback(c, id);
    }

    /**
     * Wire connection used to transmit "most recent" values.
     *
     * <p>Wire connections are used to transmit "most recent" values between connected wire members.
     * See {@link Wire} for more information on wire members.</p>
     *
     * <p>Wire connections are created by clients using {@link Wire#connect()} or
     * {@link Wire#asyncConnect(Action2, int)}. Services receive incoming wire connection requests
     * through a callback function specified using {@link Wire#setWireConnectCallback(Action2)}.
     * Services may also use the {@link WireBroadcaster} class to automate managing wire connection
     * lifecycles and sending values to all connected clients, or use {@link WireUnicastReceiver} to
     * receive an incoming value from the most recently connected client.</p>
     *
     * <p>Connecting the wire creates a connection pair, one in the client, and one in the service.
     * Each wire connection object has an InValue and an OutValue. Setting the OutValue of one will
     * cause the specified value to be transmitted to the InValue of the peer.</p>
     *
     * <p>Values can optionally be specified to have a finite lifespan using
     * {@link #setInValueLifespan(int)} and {@link #setOutValueLifespan(int)}. Lifespans can be used
     * to prevent using old values that have not been recently updated.</p>
     *
     * <p>This class is instantiated by the {@link Wire} class. It should not be instantiated by the
     * user.</p>
     */
    public class WireConnection
    {
        private WrappedWireConnection innerwire;

        private directorclass director;

        /**
         * Internal use only; called by generated code.
         *
         * @param innerwire the wrapped wire connection
         */
        public WireConnection(WrappedWireConnection innerwire)
        {
            this.innerwire = innerwire;
            director = new directorclass(this);

            innerwire.setRRDirector(director, RRObjectHeap.addObject(this));
        }

        /**
         * Called by the garbage collector. Internal use only.
         *
         * @throws Throwable if finalization fails
         */
        protected void finalize() throws Throwable
        {}

        /**
         * Get the Robot Raconteur node Endpoint ID.
         *
         * <p>Returns the endpoint associated with the {@code ClientContext} or
         * {@code ServerEndpoint} associated with the wire connection.</p>
         *
         * @return the endpoint ID
         */
        public final long getEndpoint()
        {
            return innerwire.getEndpoint();
        }

        /**
         * Get the direction of the wire.
         *
         * <p>Wires may be declared {@code readonly} or {@code writeonly} in the service definition
         * file. (If neither is specified, the wire is assumed to be full duplex.) {@code readonly}
         * wires may only send out values from service to client. {@code writeonly} wires may only
         * send out values from client to service.</p>
         *
         * @return the wire direction
         */
        public final MemberDefinition_Direction getDirection()
        {
            return innerwire.direction();
        }

        /**
         * Get the current InValue.
         *
         * <p>Gets the current InValue that was transmitted from the peer. Throws
         * {@code ValueNotSetException} if no value has been received, or the most recent value
         * lifespan has expired.</p>
         *
         * @return the current InValue
         */
        public final T getInValue()
        {
            MessageElement m = innerwire.getInValue();

            Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
            return (T)data;
        }

        /**
         * Get the current OutValue.
         *
         * <p>Gets the current OutValue that was transmitted to the peer. Throws
         * {@code ValueNotSetException} if no value has been set, or the most recent value lifespan
         * has expired.</p>
         *
         * @return the current OutValue
         */
        public final T getOutValue()
        {
            MessageElement m = innerwire.getOutValue();
            Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
            return (T)data;
        }

        /**
         * Set the OutValue for the wire connection.
         *
         * <p>The specified value will be transmitted to the peer, and will become the peer's
         * InValue. The transmission is unreliable, meaning that values may be dropped if newer
         * values arrive.</p>
         *
         * @param value the new OutValue
         */
        public final void setOutValue(T value)
        {
            MessageElement m = null;
            try
            {
                m = MessageElementUtil.newMessageElementDispose("value", RobotRaconteurNode.s().packVarType(value));
                innerwire.setOutValue(m);
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
        }

        /**
         * Get the timestamp of the last received value.
         *
         * <p>Returns the timestamp of the value in the <em>sender's</em> clock.</p>
         *
         * @return the timestamp of the last received value
         */
        public final TimeSpec getLastValueReceivedTime()
        {
            return innerwire.getLastValueReceivedTime();
        }

        /**
         * Get the timestamp of the last sent value.
         *
         * <p>Returns the timestamp of the last sent value in the <em>local</em> clock.</p>
         *
         * @return the timestamp of the last sent value
         */
        public final TimeSpec getLastValueSentTime()
        {
            return innerwire.getLastValueSentTime();
        }

        /**
         * Get if the InValue is valid.
         *
         * <p>The InValue is valid if a value has been received and the value has not expired.</p>
         *
         * @return {@code true} if the InValue is valid
         */
        public final boolean getInValueValid()
        {
            return innerwire.getInValueValid();
        }

        /**
         * Get if the OutValue is valid.
         *
         * <p>The OutValue is valid if a value has been set using {@link #setOutValue(Object)} and
         * the value has not expired.</p>
         *
         * @return {@code true} if the OutValue is valid
         */
        public final boolean getOutValueValid()
        {
            return innerwire.getOutValueValid();
        }

        /**
         * Waits for the InValue to be valid.
         *
         * <p>Blocks the current thread until the InValue is valid, with a timeout. Returns
         * {@code true} if the InValue is valid, or {@code false} if a timeout occurred.</p>
         *
         * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
         *        timeout
         * @return {@code true} if the InValue is valid, otherwise {@code false}
         */
        public final boolean waitInValueValid(int timeout)
        {
            return innerwire.waitInValueValid(timeout);
        }

        /**
         * Waits for the InValue to be valid, with no timeout.
         *
         * @return {@code true} if the InValue is valid, otherwise {@code false}
         */
        public final boolean waitInValueValid()
        {
            return waitInValueValid(-1);
        }

        /**
         * Waits for the OutValue to be valid.
         *
         * <p>Blocks the current thread until the OutValue is valid, with a timeout. Returns
         * {@code true} if the OutValue is valid, or {@code false} if a timeout occurred.</p>
         *
         * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
         *        timeout
         * @return {@code true} if the OutValue is valid, otherwise {@code false}
         */
        public final boolean waitOutValueValid(int timeout)
        {
            return innerwire.waitOutValueValid(timeout);
        }

        /**
         * Waits for the OutValue to be valid, with no timeout.
         *
         * @return {@code true} if the OutValue is valid, otherwise {@code false}
         */
        public final boolean waitOutValueValid()
        {
            return waitOutValueValid(-1);
        }

        /**
         * Close the wire connection.
         *
         * <p>Blocks until close is complete. The peer wire connection is destroyed
         * automatically.</p>
         */
        public final void close()
        {
            innerwire.close();
        }

        /**
         * Asynchronously close the wire connection with no timeout.
         *
         * <p>Same as {@link #asyncClose(Action1, int)} with a timeout of
         * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
         *
         * @param handler a handler function receiving {@code null} on success, or the exception if the
         *        operation failed
         */
        public final void asyncClose(Action1<RuntimeException> handler)
        {
            asyncClose(handler, -1);
        }

        /**
         * Asynchronously close the wire connection.
         *
         * <p>Same as {@link #close()}, but async.</p>
         *
         * @param handler a handler function receiving {@code null} on success, or the exception if the
         *        operation failed
         * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
         *        timeout
         */
        public final void asyncClose(Action1<RuntimeException> handler, int timeout)
        {
            AsyncVoidReturnDirectorImpl h = new AsyncVoidReturnDirectorImpl(handler);
            int id1 = RRObjectHeap.addObject(h);
            innerwire.asyncClose(timeout, h, id1);
        }

        private Action1<Wire<T>.WireConnection> close_callback;

        /**
         * Get the connection closed callback function.
         *
         * @return the callback function, or {@code null} if not set
         */
        public final Action1<Wire<T>.WireConnection> getWireCloseCallback()
        {
            return close_callback;
        }
        /**
         * Set the connection closed callback function.
         *
         * <p>Sets a function to invoke when the wire connection has been closed. The callback
         * function receives the wire connection that was closed.</p>
         *
         * @param value the callback function, or {@code null} to clear
         */
        public final void setWireCloseCallback(Action1<Wire<T>.WireConnection> value)
        {
            close_callback = value;
        }

        private Vector<Action3<Wire<T>.WireConnection, T, TimeSpec>> wirelisteners =
            new Vector<Action3<Wire<T>.WireConnection, T, TimeSpec>>();
        /**
         * Add a listener invoked when the InValue is changed.
         *
         * <p>The listener receives the wire connection that received the value, the new value, and
         * the value's {@code TimeSpec} timestamp in the sender's clock.</p>
         *
         * @param listener the listener to add
         */
        public void addWireValueListener(Action3<Wire<T>.WireConnection, T, TimeSpec> listener)
        {
            synchronized (wirelisteners)
            {
                wirelisteners.add(listener);
            }
        }
        /**
         * Remove a listener previously added with {@link #addWireValueListener(Action3)}.
         *
         * @param listener the listener to remove
         */
        public void removeWireValueListener(Action3<Wire<T>.WireConnection, T, TimeSpec> listener)
        {
            synchronized (wirelisteners)
            {
                wirelisteners.remove(listener);
            }
        }

        /**
         * Get whether the wire connection ignores incoming values.
         *
         * @return {@code true} if incoming values are ignored
         */
        public boolean getIgnoreInValue()
        {
            return innerwire.getIgnoreInValue();
        }

        /**
         * Set whether the wire connection should ignore incoming values.
         *
         * <p>Wire connections may optionally ignore incoming values. This is useful if the
         * connection is only being used to send out values, and received values may create a
         * potential memory leak. If ignore is {@code true}, incoming values will be discarded.</p>
         *
         * @param ignore {@code true} to ignore incoming values
         */
        public void setIgnoreInValue(boolean ignore)
        {
            innerwire.setIgnoreInValue(ignore);
        }

        /**
         * Get the lifespan of the InValue.
         *
         * <p>See {@link #setInValueLifespan(int)}.</p>
         *
         * @return the lifespan in milliseconds, or {@code RR_VALUE_LIFESPAN_INFINITE} (-1) for an infinite
         *         lifespan
         */
        public int getInValueLifespan()
        {
            return innerwire.getInValueLifespan();
        }

        /**
         * Set the lifespan of the InValue.
         *
         * <p>The InValue may optionally have a finite lifespan specified in milliseconds. Once the
         * lifespan after reception has expired, the InValue is cleared and becomes invalid.
         * Attempts to access the InValue will result in {@code ValueNotSetException}.</p>
         *
         * <p>InValue lifespans may be used to avoid using a stale value received by the wire. If
         * the lifespan is not set, the wire will continue to return the last received value, even
         * if the value is old.</p>
         *
         * @param millis the lifespan in milliseconds, or {@code RR_VALUE_LIFESPAN_INFINITE} (-1) for an
         *        infinite lifespan
         */
        public void setInValueLifespan(int millis)
        {
            innerwire.setInValueLifespan(millis);
        }

        /**
         * Get the lifespan of the OutValue.
         *
         * <p>See {@link #setOutValueLifespan(int)}.</p>
         *
         * @return the lifespan in milliseconds, or {@code RR_VALUE_LIFESPAN_INFINITE} (-1) for an infinite
         *         lifespan
         */
        public int getOutValueLifespan()
        {
            return innerwire.getOutValueLifespan();
        }

        /**
         * Set the lifespan of the OutValue.
         *
         * <p>The OutValue may optionally have a finite lifespan specified in milliseconds. Once the
         * lifespan after sending has expired, the OutValue is cleared and becomes invalid. Attempts
         * to access the OutValue will result in {@code ValueNotSetException}.</p>
         *
         * <p>OutValue lifespans may be used to avoid using a stale value sent by the wire. If the
         * lifespan is not set, the wire will continue to return the last sent value, even if the
         * value is old.</p>
         *
         * @param millis the lifespan in milliseconds, or {@code RR_VALUE_LIFESPAN_INFINITE} (-1) for an
         *        infinite lifespan
         */
        public void setOutValueLifespan(int millis)
        {
            innerwire.setOutValueLifespan(millis);
        }

        private class directorclass extends WrappedWireConnectionDirector
        {

            private WireConnection wire;

            public directorclass(WireConnection wire)
            {
                this.wire = wire;
            }

            @Override public void wireConnectionClosedCallback()
            {
                try
                {
                    if (wire.getWireCloseCallback() == null)
                    {
                        return;
                    }
                    wire.getWireCloseCallback().action(wire);
                }
                catch (Exception e)
                {
                    MessageEntry merr = new MessageEntry();
                    RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
                    RRDirectorExceptionHelper.setError(merr, RRDirectorExceptionHelper.exceptionToStackTraceString(e));
                    merr.delete();
                }
            }

            @Override public void wireValueChanged(MessageElement m, TimeSpec time)
            {
                try
                {
                    Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);

                    synchronized (wire.wirelisteners)
                    {
                        for (Enumeration<Action3<Wire<T>.WireConnection, T, TimeSpec>> e =
                                 wire.wirelisteners.elements();
                             e.hasMoreElements();)
                        {
                            Action3<Wire<T>.WireConnection, T, TimeSpec> ee = e.nextElement();
                            ee.action(wire, (T)data, time);
                        }
                    }
                }
                catch (Exception e)
                {
                    MessageEntry merr = new MessageEntry();
                    RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
                    RRDirectorExceptionHelper.setError(merr, RRDirectorExceptionHelper.exceptionToStackTraceString(e));
                    merr.delete();
                }
            }
        }
    }
}
