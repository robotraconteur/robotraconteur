package com.robotraconteur;

import java.util.Enumeration;
import java.util.Vector;
import java.lang.ref.WeakReference;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.TimeoutException;

/**
 * Subscription for {@code pipe} members that aggregates incoming packets from client pipe endpoints.
 *
 * <p>Pipe subscriptions are created using {@link ServiceSubscription#subscribePipe(String, String, int)}. This
 * function takes the type of the pipe packets, the name of the pipe member, and an optional service path of the
 * service object that owns the pipe member.</p>
 *
 * <p>Pipe subscriptions collect all incoming packets from connected pipe endpoints. When a client connects, the pipe
 * subscription will automatically connect a pipe endpoint to the pipe member specified when the
 * {@code PipeSubscription} was created. The packets received from each of the connected pipe endpoints are placed
 * into a common receive queue. This queue is read using {@link #receivePacket()} or
 * {@link #receivePacketWait(int)}. The number of packets available to receive can be checked using
 * {@link #available()}.</p>
 *
 * <p>Pipe subscriptions can also be used to send packets to all connected pipe endpoints. This is done with
 * {@link #asyncSendPacketAll(Object)}. This function behaves somewhat like a "reverse broadcaster", sending the
 * packets to all connected services.</p>
 *
 * <p>If the pipe subscription is being used to send packets but not receive them, {@link #setIgnoreReceived(boolean)}
 * should be set to true to prevent packets from queueing.</p>
 *
 * @param <T> The type of the pipe packets
 */
public class PipeSubscription<T>
{

    class WrappedPipeSubscriptionDirectorJava extends WrappedPipeSubscriptionDirector
    {
        WeakReference<PipeSubscription<T>> subscription1;

        WrappedPipeSubscriptionDirectorJava(PipeSubscription<T> subscription)
        {
            subscription1 = new WeakReference(subscription);
        }

        @Override public void pipePacketReceived(WrappedPipeSubscription v)
        {
            PipeSubscription<T> s = (PipeSubscription<T>)subscription1.get();
            if (s == null)
                return;

            synchronized (s.packetlisteners)
            {
                for (Enumeration<Action1<PipeSubscription<T>>> e = s.packetlisteners.elements(); e.hasMoreElements();)
                {
                    Action1<PipeSubscription<T>> ee = e.nextElement();
                    ee.action(s);
                }
            }
        }
    }

    WrappedPipeSubscription _subscription;

    PipeSubscription(WrappedPipeSubscription subscription)
    {
        _subscription = subscription;
        WrappedPipeSubscriptionDirectorJava director = new WrappedPipeSubscriptionDirectorJava(this);
        int id = RRObjectHeap.addObject(director);
        subscription.setRRDirector(director, id);
    }

    T unpackValue(MessageElement m)
    {
        Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
        return (T)data;
    }

    /**
     * Dequeue a packet from the receive queue.
     *
     * <p>If the receive queue is empty, an exception is thrown.</p>
     *
     * @return The dequeued packet
     */
    public T receivePacket()
    {
        WrappedService_typed_packet m = null;
        MessageElement m1 = null;
        try
        {
            m = _subscription.receivePacket();
            m1 = m.getPacket();
            return unpackValue(m1);
        }
        finally
        {
            if (m != null)
                m.finalize();
            if (m1 != null)
                m1.finalize();
        }
    }

    /**
     * Dequeue a packet from the receive queue, waiting with no timeout if the queue is empty.
     *
     * @return The dequeued packet
     * @throws TimeoutException if no packet was received
     */
    public T receivePacketWait() throws TimeoutException
    {
        return receivePacketWait(-1);
    }

    /**
     * Dequeue a packet from the receive queue, waiting with timeout if the queue is empty.
     *
     * @param millis The time to wait for a packet in milliseconds if the queue is empty, or
     *     {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) to wait forever
     * @return The dequeued packet
     * @throws TimeoutException if no packet was received before the timeout expired
     */
    public T receivePacketWait(int millis) throws TimeoutException
    {
        WrappedService_typed_packet m = null;
        MessageElement m1 = null;
        try
        {
            m = new WrappedService_typed_packet();
            boolean res = _subscription.tryReceivePacketWait(m, millis);
            if (!res)
                throw new TimeoutException("Timed out");
            m1 = m.getPacket();
            return unpackValue(m1);
        }
        finally
        {
            if (m != null)
                m.finalize();
            if (m1 != null)
                m1.finalize();
        }
    }

    /**
     * Get the number of packets available to receive.
     *
     * <p>Use {@link #receivePacket()} or {@link #receivePacketWait(int)} to receive the packets.</p>
     *
     * @return The number of packets in the receive queue
     */
    public int available()
    {
        return (int)_subscription.available();
    }

    /**
     * Get if incoming packets are ignored.
     *
     * @return true if incoming packets are ignored
     */
    public boolean getIgnoreReceived()
    {
        return _subscription.getIgnoreReceived();
    }

    /**
     * Set if incoming packets are ignored.
     *
     * <p>Set to true if the subscription is only used to send packets, to prevent packets from queueing.</p>
     *
     * @param ignore true to ignore incoming packets
     */
    public void setIgnoreReceived(boolean ignore)
    {
        _subscription.setIgnoreReceived(ignore);
    }

    /**
     * Sends a packet to all connected pipe endpoints.
     *
     * <p>Calls {@code asyncSendPacket()} on all connected pipe endpoints with the specified value. Returns
     * immediately, not waiting for transmission to complete.</p>
     *
     * @param packet The packet to send
     */
    public void asyncSendPacketAll(T packet)
    {
        WrappedPipeSubscription_send_iterator iter = new WrappedPipeSubscription_send_iterator(_subscription);
        try
        {
            while (iter.next() != null)
            {
                Object dat = null;
                MessageElement m = null;
                try
                {
                    dat = RobotRaconteurNode.s().packVarType(packet);
                    m = new MessageElement("value", dat);
                    iter.asyncSendPacket(m);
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
        }
        finally
        {
            if (iter != null)
            {
                iter.delete();
            }
        }
    }

    /**
     * Get the number of pipe endpoints currently connected.
     *
     * @return The number of active pipe endpoints
     */
    public long getActivePipeEndpointCount()
    {
        return _subscription.getActivePipeEndpointCount();
    }

    /**
     * Closes the pipe subscription.
     *
     * <p>Pipe subscriptions are automatically closed when the parent {@link ServiceSubscription} is closed or when the
     * node is shut down.</p>
     */
    public void close()
    {
        _subscription.close();
    }

    /**
     * Add a listener that is invoked when a pipe packet is received.
     *
     * <p>The listener receives the subscription. Use {@link #receivePacket()} to dequeue the packet.</p>
     *
     * @param listener The listener to add
     */
    public void addPipePacketReceivedListener(Action1<PipeSubscription<T>> listener)
    {
        synchronized (packetlisteners)
        {
            packetlisteners.add(listener);
        }
    }
    /**
     * Remove a listener previously added with {@link #addPipePacketReceivedListener(Action1)}.
     *
     * @param listener The listener to remove
     */
    public void removePipePacketReceivedListener(Action1<PipeSubscription<T>> listener)
    {
        synchronized (packetlisteners)
        {
            packetlisteners.remove(listener);
        }
    }

    Vector<Action1<PipeSubscription<T>>> packetlisteners = new Vector<Action1<PipeSubscription<T>>>();
}
