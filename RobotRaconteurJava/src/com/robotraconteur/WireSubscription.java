package com.robotraconteur;

import java.util.Enumeration;
import java.util.Vector;
import java.lang.ref.WeakReference;
import java.util.HashMap;
import java.util.Map;

/**
 * Subscription for {@code wire} members that aggregates the values from client wire connections.
 *
 * <p>Wire subscriptions are created using {@link ServiceSubscription#subscribeWire(String, String)}. This function
 * takes the type of the wire value, the name of the wire member, and an optional service path of the service object
 * that owns the wire member.</p>
 *
 * <p>Wire subscriptions aggregate the InValue from all active wire connections. When a client connects, the wire
 * subscription will automatically create wire connections to the wire member specified when the
 * {@code WireSubscription} was created. The InValue of all the active wire connections are collected, and the most
 * recent one is used as the current InValue of the wire subscription. The current value can be accessed using
 * {@link #getInValue()}.</p>
 *
 * <p>The lifespan of the InValue can be configured using {@link #setInValueLifespan(int)}. It is recommended that the
 * lifespan be configured, so that the value will expire if the subscription stops receiving fresh in values.</p>
 *
 * <p>The wire subscription can also be used to set the OutValue of all active wire connections. This behaves similar
 * to a "reverse broadcaster", sending the same value to all connected services. See
 * {@link #setOutValueAll(Object)}.</p>
 *
 * @param <T> The value type used by the wire
 */
public class WireSubscription<T>
{

    class WrappedWireSubscriptionDirectorJava extends WrappedWireSubscriptionDirector
    {
        WeakReference<WireSubscription<T>> subscription1;

        WrappedWireSubscriptionDirectorJava(WireSubscription<T> subscription)
        {
            subscription1 = new WeakReference(subscription);
        }

        @Override
        public void wireValueChanged(WrappedWireSubscription v, WrappedService_typed_packet value, TimeSpec time)
        {
            WireSubscription<T> s = (WireSubscription<T>)subscription1.get();
            if (s == null)
                return;

            T v1;

            MessageElement packet = value.getPacket();
            try
            {
                v1 = s.unpackValue(packet);
            }
            finally
            {
                if (packet != null)
                    packet.finalize();
                if (value != null)
                    value.finalize();
            }

            synchronized (s.wirelisteners)
            {
                for (Enumeration<Action3<WireSubscription<T>, T, TimeSpec>> e = s.wirelisteners.elements();
                     e.hasMoreElements();)
                {
                    Action3<WireSubscription<T>, T, TimeSpec> ee = e.nextElement();
                    ee.action(s, (T)v1, time);
                }
            }
        }
    }

    WrappedWireSubscription _subscription;

    WireSubscription(WrappedWireSubscription subscription)
    {
        _subscription = subscription;
        WrappedWireSubscriptionDirectorJava director = new WrappedWireSubscriptionDirectorJava(this);
        int id = RRObjectHeap.addObject(director);
        subscription.setRRDirector(director, id);
    }

    T unpackValue(MessageElement m)
    {
        Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
        return (T)data;
    }

    /**
     * Get the current InValue.
     *
     * <p>Throws {@link ValueNotSetException} if no valid value is available.</p>
     *
     * @return The current InValue
     */
    public T getInValue()
    {
        WrappedService_typed_packet m = null;
        MessageElement m1 = null;
        try
        {
            m = _subscription.getInValue();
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
     * Wait for a valid InValue to be received from a client, with no timeout.
     *
     * <p>Blocks the current thread until a value is received.</p>
     *
     * @return true if the value is valid, otherwise false
     */
    public boolean waitInValueValid()
    {
        return waitInValueValid(-1);
    }

    /**
     * Wait for a valid InValue to be received from a client.
     *
     * <p>Blocks the current thread until a value is received or the timeout expires.</p>
     *
     * @param timeout The timeout in milliseconds, or {@code RobotRaconteurNode.RR_TIMEOUT_INFINITE} (-1) for no
     *     timeout
     * @return true if the value is valid, otherwise false
     */
    public boolean waitInValueValid(int timeout)
    {
        return _subscription.waitInValueValid(timeout);
    }

    /**
     * Get if the InValue is ignored.
     *
     * @return true if the InValue is ignored
     */
    public boolean getIgnoreInValue()
    {
        return _subscription.getIgnoreInValue();
    }

    /**
     * Set if the InValue is ignored.
     *
     * <p>Set to true if the subscription is only used to send values with {@link #setOutValueAll(Object)}.</p>
     *
     * @param ignore true to ignore the InValue
     */
    public void setIgnoreInValue(boolean ignore)
    {
        _subscription.setIgnoreInValue(ignore);
    }

    /**
     * Get the InValue lifespan in milliseconds.
     *
     * <p>The value will expire after the specified lifespan, becoming invalid. -1 means infinite lifespan.</p>
     *
     * @return The InValue lifespan in milliseconds
     */
    public int getInValueLifespan()
    {
        return _subscription.getInValueLifespan();
    }

    /**
     * Set the InValue lifespan in milliseconds.
     *
     * <p>The value will expire after the specified lifespan, becoming invalid. Use -1 for infinite lifespan.</p>
     *
     * @param millis The InValue lifespan in milliseconds
     */
    public void setInValueLifespan(int millis)
    {
        _subscription.setInValueLifespan(millis);
    }

    /**
     * Set the OutValue for all active wire connections.
     *
     * <p>Behaves like a "reverse broadcaster". Sets the OutValue of all connected wire connections.</p>
     *
     * @param value The new OutValue
     */
    public void setOutValueAll(T value)
    {
        WrappedWireSubscription_send_iterator iter = new WrappedWireSubscription_send_iterator(_subscription);
        try
        {
            while (iter.next() != null)
            {
                Object dat = null;
                MessageElement m = null;
                try
                {
                    dat = RobotRaconteurNode.s().packVarType(value);
                    m = new MessageElement("value", dat);
                    iter.setOutValue(m);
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
     * Get the number of wire connections currently connected.
     *
     * @return The number of active wire connections
     */
    public long getActiveWireConnectionCount()
    {
        return _subscription.getActiveWireConnectionCount();
    }

    /**
     * Closes the wire subscription.
     *
     * <p>Wire subscriptions are automatically closed when the parent {@link ServiceSubscription} is closed or when the
     * node is shut down.</p>
     */
    public void close()
    {
        _subscription.close();
    }

    Vector<Action3<WireSubscription<T>, T, TimeSpec>> wirelisteners =
        new Vector<Action3<WireSubscription<T>, T, TimeSpec>>();

    /**
     * Add a listener that is invoked when the InValue changes.
     *
     * <p>The listener receives the subscription, the new value, and the {@link TimeSpec} timestamp of the value.</p>
     *
     * @param listener The listener to add
     */
    public void addWireValueChangedListener(Action3<WireSubscription<T>, T, TimeSpec> listener)
    {
        synchronized (wirelisteners)
        {
            wirelisteners.add(listener);
        }
    }
    /**
     * Remove a listener previously added with {@link #addWireValueChangedListener(Action3)}.
     *
     * @param listener The listener to remove
     */
    public void removeWireValueChangedListener(Action3<WireSubscription<T>, T, TimeSpec> listener)
    {
        synchronized (wirelisteners)
        {
            wirelisteners.remove(listener);
        }
    }
}
