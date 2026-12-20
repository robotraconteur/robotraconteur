package com.robotraconteur;

import java.util.*;

/**
 * {@code pipe} member type interface.
 *
 * <p>The Pipe class implements the {@code pipe} member type. Pipes are declared in service
 * definition files using the {@code pipe} keyword within object declarations. Pipes provide
 * reliable packet streaming between clients and services. They work by creating pipe endpoint pairs
 * (peers), with one endpoint in the client, and one in the service. Packets are transmitted between
 * endpoint pairs. Packets sent by one endpoint are received by the other, where they are placed in
 * a receive queue. Received packets can then be retrieved from the receive queue.</p>
 *
 * <p>Pipe endpoints are created by the client using {@link #connect()}, {@link #connect(int)} or
 * {@link #asyncConnect(int, Action2, int)}. Services receive incoming connection requests through a
 * callback function. This callback is configured using {@link #setPipeConnectCallback(Action1)}.
 * Services may also use the {@link PipeBroadcaster} class to automate managing pipe endpoint
 * lifecycles and sending packets to all connected client endpoints. If
 * {@link #setPipeConnectCallback(Action1)} is used, the service is responsible for keeping track of
 * endpoints as they connect and disconnect. See {@link PipeEndpoint} for details on sending and
 * receiving packets.</p>
 *
 * <p>Pipe endpoints are <em>indexed</em>, meaning that more than one endpoint pair can be created
 * between the client and the service.</p>
 *
 * <p>Pipes may be <em>unreliable</em>, meaning that packets may arrive out of order or be dropped.
 * Use {@link PipeEndpoint#isUnreliable()} to check for unreliable pipes. The member modifier
 * {@code unreliable} is used to specify that a pipe should be unreliable.</p>
 *
 * <p>Pipes may be declared {@code readonly} or {@code writeonly}. If neither is specified, the pipe
 * is assumed to be full duplex. {@code readonly} pipes may only send packets from service to
 * client. {@code writeonly} pipes may only send packets from client to service. Use
 * {@link #getDirection()} to determine the direction of the pipe.</p>
 *
 * <p>The {@link PipeBroadcaster} is often used to simplify the use of pipes. See
 * {@link PipeBroadcaster} for more information.</p>
 *
 * <p>This class is instantiated by the node. It should not be instantiated by the user. Clients
 * access pipes through the generated client stub, and services receive them through the generated
 * skeleton, for example by implementing a {@code set_} method for the pipe member.</p>
 *
 * @param <T> the packet data type
 */
public class Pipe<T>
{
    Object innerpipe;

    private String m_Membername;
    MemberDefinition_Direction direction;

    /**
     * Get the pipe member name.
     *
     * @return the member name
     */
    public final String getMemberName()
    {
        return m_Membername;
    }

    /**
     * Get the direction of the pipe.
     *
     * <p>Pipes may be declared {@code readonly} or {@code writeonly} in the service definition
     * file. (If neither is specified, the pipe is assumed to be full duplex.) {@code readonly}
     * pipes may only send packets from service to client. {@code writeonly} pipes may only send
     * packets from client to service.</p>
     *
     * @return the pipe direction
     */
    public final MemberDefinition_Direction getDirection()
    {
        return this.direction;
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerpipe the wrapped client pipe
     */
    public Pipe(WrappedPipeClient innerpipe)
    {

        this.innerpipe = innerpipe;
        m_Membername = innerpipe.getMemberName();
        this.direction = innerpipe.direction();
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerpipe the wrapped service pipe
     */
    public Pipe(WrappedPipeServer innerpipe)
    {
        this.innerpipe = innerpipe;
        m_Membername = innerpipe.getMemberName();
        this.direction = innerpipe.direction();
    }

    /**
     * Called by the garbage collector. Internal use only.
     *
     * @throws Throwable if finalization fails
     */
    protected void finalize() throws Throwable
    {
        if (innerpipe instanceof WrappedPipeServer)
        {}
    }

    /**
     * Not supported; the pipe connect callback is write-only.
     *
     * @return never returns normally
     * @throws RuntimeException always
     */
    public final Action1<Pipe<T>.PipeEndpoint> getPipeConnectCallback()
    {
        throw new RuntimeException("Read only property");
    }
    /**
     * Set the pipe endpoint connected callback function.
     *
     * <p>Callback function invoked when a client attempts to connect a pipe endpoint. The callback
     * will receive the incoming pipe endpoint as a parameter. The service must maintain a reference
     * to the pipe endpoint, but the pipe will retain ownership of the endpoint until it is
     * closed.</p>
     *
     * <p>The callback may throw an exception to reject the incoming connect request.</p>
     *
     * <p>Note: The connect callback is configured automatically by {@link PipeBroadcaster}.</p>
     *
     * <p>Only valid for services. Will throw an exception on the client side.</p>
     *
     * @param value the callback function, receiving the new pipe endpoint
     */
    public final void setPipeConnectCallback(Action1<Pipe<T>.PipeEndpoint> value)
    {
        connectdirectorclass c = new connectdirectorclass(this, value);
        int id = RRObjectHeap.addObject(c);
        ((WrappedPipeServer)this.innerpipe).setWrappedPipeConnectCallback(c, id);
    }

    /**
     * Connect a pipe endpoint using any available index.
     *
     * <p>Same as {@link #connect(int)} with an index of -1.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @return the connected pipe endpoint
     */
    public Pipe<T>.PipeEndpoint connect()
    {
        return connect(-1);
    }

    /**
     * Connect a pipe endpoint.
     *
     * <p>Creates a connected pipe endpoint pair, and returns the local endpoint. Use to create the
     * streaming data connection to the service. Pipe endpoints are indexed, meaning that connect
     * may be called multiple times for the same client connection to create multiple pipe endpoint
     * pairs. For most cases -1 can be used to automatically select an available index.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param index the index of the pipe endpoint, or -1 to automatically select an index
     * @return the connected pipe endpoint
     */
    public final Pipe<T>.PipeEndpoint connect(int index)
    {

        return new PipeEndpoint(((WrappedPipeClient)innerpipe).connect(index));
    }

    /**
     * Asynchronously connect a pipe endpoint using any available index and no timeout.
     *
     * <p>Same as {@link #asyncConnect(int, Action2, int)} with an index of -1 and a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param handler a handler function receiving the connected pipe endpoint, or an exception if the
     *        operation failed
     */
    public final void asyncConnect(Action2<PipeEndpoint, RuntimeException> handler)
    {
        asyncConnect(-1, handler, -1);
    }

    /**
     * Asynchronously connect a pipe endpoint using any available index.
     *
     * <p>Same as {@link #asyncConnect(int, Action2, int)} with an index of -1.</p>
     *
     * @param handler a handler function receiving the connected pipe endpoint, or an exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncConnect(Action2<PipeEndpoint, RuntimeException> handler, int timeout)
    {
        asyncConnect(-1, handler, timeout);
    }

    /**
     * Asynchronously connect a pipe endpoint with no timeout.
     *
     * <p>Same as {@link #asyncConnect(int, Action2, int)} with a timeout of
     * {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE}.</p>
     *
     * @param index the index of the pipe endpoint, or -1 to automatically select an index
     * @param handler a handler function receiving the connected pipe endpoint, or an exception if the
     *        operation failed
     */
    public final void asyncConnect(int index, Action2<PipeEndpoint, RuntimeException> handler)
    {
        asyncConnect(index, handler, -1);
    }

    /**
     * Asynchronously connect a pipe endpoint.
     *
     * <p>Same as {@link #connect(int)}, but async. The handler is invoked with the connected
     * {@link PipeEndpoint} and {@code null}, or with {@code null} and the exception on failure.</p>
     *
     * <p>Only valid on clients. Will throw an exception on the service side.</p>
     *
     * @param index the index of the pipe endpoint, or -1 to automatically select an index
     * @param handler a handler function receiving the connected pipe endpoint, or an exception if the
     *        operation failed
     * @param timeout timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no
     *        timeout
     */
    public final void asyncConnect(int index, Action2<PipeEndpoint, RuntimeException> handler, int timeout)
    {
        AsyncConnectDirectorImpl h = new AsyncConnectDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
        ((WrappedPipeClient)innerpipe).asyncConnect(index, timeout, h, id);
    }

    /*public static interface PipeConnectCallbackFunction<U>
    {
        void connect(Pipe<U>.PipeEndpoint newpipe);
    }

    public static interface PipeClosedCallbackFunction<U>
    {
        void closed(Pipe<U>.PipeEndpoint closedpipe);
    }


    public static interface PipePacketReceivedListener<U>
    {
        void packetreceived(Pipe<U>.PipeEndpoint e);
    }


    public static interface PipePacketAckReceivedListener<U>
    {
        void packetackreceived(Pipe<U>.PipeEndpoint e, long packetnum);
    }*/

    private class AsyncConnectDirectorImpl extends AsyncPipeEndpointReturnDirector
    {
        Action2<PipeEndpoint, RuntimeException> handler_func = null;

        public AsyncConnectDirectorImpl(Action2<PipeEndpoint, RuntimeException> handler_func)
        {
            this.handler_func = handler_func;
        }

        @Override public void handler(WrappedPipeEndpoint m, HandlerErrorInfo error)
        {

            if (error.getError_code() != 0)
            {

                this.handler_func.action(null, RobotRaconteurExceptionUtil.errorInfoToException(error));

                return;
            }

            PipeEndpoint e = null;

            try
            {
                e = new PipeEndpoint(m);
            }
            catch (RuntimeException ee)
            {
                handler_func.action(null, ee);
                return;
            }

            handler_func.action(e, null);
        }
    }

    private class connectdirectorclass extends WrappedPipeServerConnectDirector
    {
        private Pipe<T> pipe;
        private Action1<Pipe<T>.PipeEndpoint> handler;

        public connectdirectorclass(Pipe<T> pipe, Action1<Pipe<T>.PipeEndpoint> handler)
        {
            this.pipe = pipe;
            this.handler = handler;
        }

        @Override public void pipeConnectCallback(WrappedPipeEndpoint pipeendpoint)
        {
            try
            {
                handler.action(new PipeEndpoint(pipeendpoint));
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

    /**
     * Pipe endpoint used to transmit reliable or unreliable data streams.
     *
     * <p>Pipe endpoints are used to communicate data between connected pipe members. See
     * {@link Pipe} for more information on pipe members.</p>
     *
     * <p>Pipe endpoints are created by clients using {@link Pipe#connect(int)} or
     * {@link Pipe#asyncConnect(int, Action2, int)}. Services receive incoming pipe endpoint
     * connection requests through a callback function specified using
     * {@link Pipe#setPipeConnectCallback(Action1)}. Services may also use the
     * {@link PipeBroadcaster} class to automate managing pipe endpoint lifecycles and sending
     * packets to all connected client endpoints.</p>
     *
     * <p>Pipe endpoints are <em>indexed</em>, meaning that more than one pipe endpoint pair can be
     * created using the same member. This means that multiple data streams can be created
     * independent of each other between the client and service using the same member.</p>
     *
     * <p>Pipes send reliable packet streams between connected client/service endpoint pairs.
     * Packets are sent using {@link #sendPacket(Object)} or
     * {@link #asyncSendPacket(Object, Action2)}. Packets are read from the receive queue using
     * {@link #receivePacket()}, {@link #receivePacketWait(int)},
     * {@link #TryReceivePacketWait(int, boolean)} or {@link #peekNextPacket()}. The endpoint is
     * closed using {@link #close()} or {@link #asyncClose(Action1, int)}.</p>
     *
     * <p>This class is instantiated by the {@link Pipe} class. It should not be instantiated by the
     * user.</p>
     */
    public class PipeEndpoint
    {
        private WrappedPipeEndpoint innerpipe;

        private directorclass director;

        /**
         * Internal use only; called by generated code.
         *
         * @param innerpipe the wrapped pipe endpoint
         */
        public PipeEndpoint(WrappedPipeEndpoint innerpipe)
        {
            this.innerpipe = innerpipe;
            director = new directorclass(this);

            innerpipe.setRRDirector(director, RRObjectHeap.addObject(this));
        }

        /**
         * Called by the garbage collector. Internal use only.
         *
         * @throws Throwable if finalization fails
         */
        protected void finalize() throws Throwable
        {}

        /**
         * Get the pipe endpoint index used when the endpoint connected.
         *
         * @return the pipe endpoint index
         */
        public final int getIndex()
        {
            return innerpipe.getIndex();
        }

        /**
         * Get the Robot Raconteur node Endpoint ID.
         *
         * <p>Gets the endpoint associated with the {@code ClientContext} or {@code ServerEndpoint}
         * associated with the pipe endpoint.</p>
         *
         * @return the endpoint ID
         */
        public final long getEndpoint()
        {
            return innerpipe.getEndpoint();
        }

        /**
         * Get if the pipe endpoint requests packet acks.
         *
         * @return {@code true} if packet acks are requested
         */
        public final boolean getRequestPacketAck()
        {
            return innerpipe.getRequestPacketAck();
        }
        /**
         * Set if the pipe endpoint should request packet acks.
         *
         * <p>Packet acks are generated by receiving endpoints to inform the sender that a packet
         * has been received. The ack contains the packet index, the sequence number of the packet.
         * Packet acks are used for flow control by {@link PipeBroadcaster}.</p>
         *
         * @param value {@code true} to request packet acks
         */
        public final void setRequestPacketAck(boolean value)
        {
            innerpipe.setRequestPacketAck(value);
        }

        /**
         * Get whether the pipe endpoint ignores incoming packets.
         *
         * @return {@code true} if incoming packets are ignored
         */
        public final boolean getIgnoreReceived()
        {
            return innerpipe.getIgnoreReceived();
        }
        /**
         * Set whether the pipe endpoint should ignore incoming packets.
         *
         * <p>Pipe endpoints may optionally ignore incoming data. This is useful if the endpoint is
         * only being used to send packets, and received packets may create a potential memory leak
         * if they are not being removed from the queue. If ignore is {@code true}, incoming packets
         * will be discarded and will not be added to the receive queue.</p>
         *
         * @param value {@code true} to ignore incoming packets
         */
        public final void setIgnoreReceived(boolean value)
        {
            innerpipe.setIgnoreReceived(value);
        }

        private Action1<Pipe<T>.PipeEndpoint> close_callback;

        /**
         * Get the endpoint closed callback function.
         *
         * @return the callback function, or {@code null} if not set
         */
        public final Action1<Pipe<T>.PipeEndpoint> getPipeCloseCallback()
        {
            return close_callback;
        }
        /**
         * Set the endpoint closed callback function.
         *
         * <p>Sets a function to invoke when the pipe endpoint has been closed. The callback
         * function receives the pipe endpoint that was closed.</p>
         *
         * @param value the callback function, or {@code null} to clear
         */
        public final void setPipeCloseCallback(Action1<Pipe<T>.PipeEndpoint> value)
        {
            close_callback = value;
        }

        /**
         * Return the number of packets in the receive queue.
         *
         * <p>Invalid for {@code writeonly} pipes.</p>
         *
         * @return the number of packets available
         */
        public final int available()
        {
            return (int)innerpipe.available();
        }

        /**
         * Get if the pipe endpoint is unreliable.
         *
         * <p>Pipe members may be declared as {@code unreliable} using member modifiers in the
         * service definition. Pipes confirm unreliable operation when pipe endpoints are
         * connected.</p>
         *
         * @return {@code true} if the pipe endpoint is unreliable
         */
        public final boolean isUnreliable()
        {
            return innerpipe.isUnreliable();
        }

        /**
         * Get the direction of the pipe.
         *
         * <p>Pipes may be declared {@code readonly} or {@code writeonly} in the service definition
         * file. (If neither is specified, the pipe is assumed to be full duplex.) {@code readonly}
         * pipes may only send packets from service to client. {@code writeonly} pipes may only send
         * packets from client to service.</p>
         *
         * @return the pipe direction
         */
        public final MemberDefinition_Direction getDirection()
        {
            return innerpipe.direction();
        }

        /**
         * Peeks the next packet in the receive queue.
         *
         * <p>Returns the first packet in the receive queue, but does not remove it from the queue.
         * Throws an exception if there are no packets in the receive queue.</p>
         *
         * @return the next packet in the receive queue
         */
        public final T peekNextPacket()
        {
            MessageElement m = null;
            try
            {
                m = innerpipe.peekNextPacket();
                Object data = RobotRaconteurNode.s().unpackVarType(m);

                return (T)data;
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
        }

        /**
         * Receive the next packet in the receive queue.
         *
         * <p>Receive the next packet from the receive queue. This function will throw an exception
         * if there are no packets in the receive queue. Use {@link #receivePacketWait(int)} to
         * block until a packet has been received.</p>
         *
         * @return the received packet
         */
        public final T receivePacket()
        {
            MessageElement m = null;
            try
            {
                m = innerpipe.receivePacket();
                Object data = RobotRaconteurNode.s().unpackVarType(m);

                return (T)data;
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
        }

        /**
         * Peek the next packet in the receive queue, blocking with no timeout if the queue is
         * empty.
         *
         * @return the next packet in the receive queue
         */
        public final T peekNextPacketWait()
        {
            return peekNextPacketWait(-1);
        }

        /**
         * Peek the next packet in the receive queue, blocking if the queue is empty.
         *
         * <p>Same as {@link #peekNextPacket()}, but blocks if the queue is empty.</p>
         *
         * @param timeout timeout in milliseconds to wait for a packet, or
         *        {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no timeout
         * @return the next packet in the receive queue
         */
        public final T peekNextPacketWait(int timeout)
        {
            MessageElement m = null;
            try
            {
                m = innerpipe.peekNextPacketWait(timeout);
                Object data = RobotRaconteurNode.s().unpackVarType(m);

                return (T)data;
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
        }

        /**
         * Receive the next packet in the receive queue, blocking with no timeout if the queue is
         * empty.
         *
         * @return the received packet
         */
        public final T receivePacketWait()
        {
            return receivePacketWait(-1);
        }

        /**
         * Receive the next packet in the receive queue, blocking if the queue is empty.
         *
         * <p>Same as {@link #receivePacket()}, but blocks if the queue is empty.</p>
         *
         * @param timeout timeout in milliseconds to wait for a packet, or
         *        {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no timeout
         * @return the received packet
         */
        public final T receivePacketWait(int timeout)
        {
            MessageElement m = null;
            try
            {
                m = innerpipe.receivePacketWait(timeout);
                Object data = RobotRaconteurNode.s().unpackVarType(m);

                return (T)data;
            }
            finally
            {
                if (m != null)
                    m.delete();
            }
        }

        /**
         * Result of {@link PipeEndpoint#TryReceivePacketWait(int, boolean)}.
         */
        public class TryReceivePacketWaitResult
        {
            /**
             * {@code true} if a packet was received, otherwise {@code false}.
             */
            public boolean result = false;
            /**
             * The received packet, valid only if {@link #result} is {@code true}.
             */
            public T packet;
        }

        /**
         * Try receiving a packet, blocking with no timeout if the queue is empty.
         *
         * <p>Same as {@link #TryReceivePacketWait(int, boolean)} with an infinite timeout and
         * {@code peek} set to {@code false}.</p>
         *
         * @return the result, containing whether a packet was received and the packet
         */
        public final TryReceivePacketWaitResult TryReceivePacketWait()
        {
            return TryReceivePacketWait(-1, false);
        }

        /**
         * Try receiving a packet, optionally blocking if the queue is empty.
         *
         * <p>Same as {@link #TryReceivePacketWait(int, boolean)} with {@code peek} set to
         * {@code false}.</p>
         *
         * @param timeout the timeout in milliseconds. Set to zero for non-blocking operation, or
         *        {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no timeout
         * @return the result, containing whether a packet was received and the packet
         */
        public final TryReceivePacketWaitResult TryReceivePacketWait(int timeout)
        {
            return TryReceivePacketWait(timeout, false);
        }

        /**
         * Try receiving a packet, optionally blocking if the queue is empty.
         *
         * <p>Try receiving a packet with various options. The result reports whether a packet has
         * been received, instead of throwing an exception on failure. The timeout and peek
         * parameters can be used to modify behavior to provide functionality similar to the various
         * receive and peek functions.</p>
         *
         * @param timeout the timeout in milliseconds. Set to zero for non-blocking operation, an arbitrary
         *        value in milliseconds for a finite duration timeout, or
         *        {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} for no timeout
         * @param peek if {@code true}, the packet is not removed from the receive queue
         * @return the result, containing whether a packet was received and the packet
         */
        public final TryReceivePacketWaitResult TryReceivePacketWait(int timeout, boolean peek)
        {
            TryReceivePacketWaitResult o = new TryReceivePacketWaitResult();
            o.result = false;

            WrappedTryReceivePacketWaitResult res = innerpipe.tryReceivePacketWait(timeout, peek);
            try
            {
                if (!res.getRes())
                    return o;
                Object data = RobotRaconteurNode.s().unpackVarType(res.getPacket());
                o.result = true;
                o.packet = (T)data;
                return o;
            }
            finally
            {
                if (res != null)
                    res.delete();
            }
        }

        /**
         * Sends a packet to the peer endpoint.
         *
         * <p>If the pipe is reliable, the packets are guaranteed to arrive in order. If the pipe is
         * set to unreliable, "best effort" is made to deliver packets, and they are not guaranteed
         * to arrive in order. This function will block until the packet has been transmitted by the
         * transport. It will return before the peer endpoint has received the packet.</p>
         *
         * @param data the packet to send
         * @return the packet number of the sent packet
         */
        public final long sendPacket(T data)
        {
            Object dat = null;
            MessageElement m = null;
            try
            {
                dat = RobotRaconteurNode.s().packVarType(data);
                m = new MessageElement("value", dat);
                return innerpipe.sendPacket(m);
            }
            finally
            {
                if (m != null)
                    m.delete();
                if (dat != null)
                {
                    if (dat instanceof MessageElementData)
                    {
                        ((MessageElementData)dat).delete();
                    }
                }
            }
        }

        /**
         * Send a packet to the peer endpoint asynchronously.
         *
         * <p>Same as {@link #sendPacket(Object)}, but async. The handler receives the sent packet
         * number and {@code null}, or {@code null} and the exception on failure.</p>
         *
         * @param data the packet to send
         * @param handler a handler function receiving the packet number, or an exception if the operation
         *        failed
         */
        public final void asyncSendPacket(T data, Action2<Long, RuntimeException> handler)
        {
            Object dat = null;
            MessageElement m = null;
            AsyncUInt32ReturnDirectorImpl h = new AsyncUInt32ReturnDirectorImpl(handler);

            try
            {
                dat = RobotRaconteurNode.s().packVarType(data);
                m = new MessageElement("value", dat);
                int id1 = RRObjectHeap.addObject(h);
                innerpipe.asyncSendPacket(m, h, id1);
            }
            finally
            {
                if (m != null)
                    m.delete();
                if (dat != null)
                {
                    if (dat instanceof MessageElementData)
                    {
                        ((MessageElementData)dat).delete();
                    }
                }
            }
        }

        /**
         * Close the pipe endpoint.
         *
         * <p>Blocks until close is complete. The peer endpoint is destroyed automatically.</p>
         */
        public final void close()
        {
            innerpipe.close();
        }

        /**
         * Asynchronously close the pipe endpoint with no timeout.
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
         * Asynchronously close the pipe endpoint.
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
            innerpipe.asyncClose(timeout, h, id1);
        }

        private Vector<Action1<Pipe<T>.PipeEndpoint>> packetlisteners = new Vector<Action1<Pipe<T>.PipeEndpoint>>();
        /**
         * Add a listener invoked when a packet has been received.
         *
         * <p>The listener receives the pipe endpoint that received the packet. Use
         * {@link #receivePacket()} to retrieve the packet.</p>
         *
         * @param listener the listener to add
         */
        public void addPacketReceivedListener(Action1<Pipe<T>.PipeEndpoint> listener)
        {
            synchronized (packetlisteners)
            {
                packetlisteners.add(listener);
            }
        }
        /**
         * Remove a listener previously added with {@link #addPacketReceivedListener(Action1)}.
         *
         * @param listener the listener to remove
         */
        public void removePacketReceivedListener(Action1<Pipe<T>.PipeEndpoint> listener)
        {
            synchronized (packetlisteners)
            {
                packetlisteners.remove(listener);
            }
        }

        private Vector<Action2<Pipe<T>.PipeEndpoint, Long>> packetacklisteners =
            new Vector<Action2<Pipe<T>.PipeEndpoint, Long>>();
        /**
         * Add a listener invoked when a packet ack has been received.
         *
         * <p>Packet acks are generated if {@link #setRequestPacketAck(boolean)} is set to
         * {@code true}. The receiving endpoint generates acks to inform the sender that the packet
         * has been received.</p>
         *
         * <p>The listener receives the pipe endpoint that received the packet ack and the packet
         * number that is being acked.</p>
         *
         * @param listener the listener to add
         */
        public void addPacketAckReceivedListener(Action2<Pipe<T>.PipeEndpoint, Long> listener)
        {
            synchronized (packetacklisteners)
            {
                packetacklisteners.add(listener);
            }
        }
        /**
         * Remove a listener previously added with {@link #addPacketAckReceivedListener(Action2)}.
         *
         * @param listener the listener to remove
         */
        public void removePacketAckReceivedListener(Action2<Pipe<T>.PipeEndpoint, Long> listener)
        {
            synchronized (packetacklisteners)
            {
                packetacklisteners.remove(listener);
            }
        }

        private class directorclass extends WrappedPipeEndpointDirector
        {
            private PipeEndpoint pipe;
            public directorclass(PipeEndpoint pipe)
            {
                this.pipe = pipe;
            }

            @Override public void packetAckReceivedEvent(long packetnum)
            {
                try
                {
                    synchronized (pipe.packetacklisteners)
                    {
                        for (Enumeration<Action2<Pipe<T>.PipeEndpoint, Long>> e = pipe.packetacklisteners.elements();
                             e.hasMoreElements();)
                        {
                            Action2<Pipe<T>.PipeEndpoint, Long> ee = e.nextElement();
                            ee.action(pipe, (long)packetnum);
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

            @Override public void packetReceivedEvent()
            {
                try
                {
                    synchronized (pipe.packetlisteners)
                    {
                        for (Enumeration<Action1<Pipe<T>.PipeEndpoint>> e = pipe.packetlisteners.elements();
                             e.hasMoreElements();)
                        {
                            Action1<Pipe<T>.PipeEndpoint> ee = e.nextElement();
                            ee.action(pipe);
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

            @Override public void pipeEndpointClosedCallback()
            {
                try
                {
                    if (pipe.getPipeCloseCallback() == null)
                    {
                        return;
                    }
                    pipe.getPipeCloseCallback().action(pipe);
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
