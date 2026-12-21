package com.robotraconteur;

import java.lang.ref.WeakReference;
import java.util.*;

/**
 * Receive the InValue from the most recent connection.
 *
 * <p>WireUnicastReceiver is used by services to receive a value from a single client. When a client
 * sets its OutValue, this value is transmitted to the service using packets, and becomes the
 * service's InValue for that connection. Service wires can have multiple active clients, so the
 * service needs to choose which connection is "active". The WireUnicastReceiver selects the "most
 * recent" connection, and returns that connection's InValue. Any existing connections are closed.
 * WireUnicastReceiver should only be used with wires that are declared {@code writeonly}. It is
 * recommended that object locks be used to protect from concurrent access when unicast receivers
 * are used.</p>
 *
 * <p>WireUnicastReceiver is initialized by the user, or by default implementation classes generated
 * by RobotRaconteurGen ({@code *_default_impl}). Default implementation classes will automatically
 * instantiate unicast receivers for wires marked {@code writeonly}. If default implementation
 * classes are not used, the unicast receiver must be instantiated manually. It is recommended this
 * be done using the {@link IRRServiceObject} interface in the overridden
 * {@code RRServiceObjectInit()} method. This method is called after the wires have been
 * instantiated by the service.</p>
 *
 * <p>The current InValue is received using {@link #getInValue()}. Use
 * {@link #addInValueListener(Action3)} to monitor for changes to the InValue.</p>
 *
 * <p>Clients may also use {@link Wire#pokeOutValue(Object)} or
 * {@link Wire#asyncPokeOutValue(Object, Action1, int)} to update the unicast receiver's value.</p>
 *
 * @param <T> the value type
 */
public class WireUnicastReceiver<T>
{

    /**
     * Internal use only. The wrapped native wire unicast receiver.
     */
    protected WrappedWireUnicastReceiver innerwire;
    /**
     * Internal use only. The value type definition of the wire.
     */
    protected TypeDefinition type;
    /**
     * The wire associated with this unicast receiver.
     */
    protected Wire<T> wire;

    /**
     * Construct a new WireUnicastReceiver.
     *
     * @param wire the wire to receive values from. Must be a wire from a service object. Specifying a
     *        client wire will result in an exception.
     */
    public WireUnicastReceiver(Wire<T> wire)
    {
        this.wire = wire;
        this.innerwire = new WrappedWireUnicastReceiver();
        this.innerwire.init((WrappedWireServer)wire.innerwire);
        this.type = ((WrappedWireServer)wire.innerwire).getType();
        ValueChangedDirector<T> cb = new ValueChangedDirector<T>(this);
        int id = RRObjectHeap.addObject(cb);
        this.innerwire.addInValueChangedListener(cb, id);
    }

    /**
     * Get the associated wire.
     *
     * @return the wire
     */
    public Wire<T> getWire()
    {
        return wire;
    }

    /**
     * Get the current InValue.
     *
     * <p>Gets the current InValue that was received from the active connection. Throws
     * {@code ValueNotSetException} if no value has been received, or the most recent value lifespan
     * has expired.</p>
     *
     * @return the current InValue
     */
    public T getInValue()
    {
        TimeSpec ts = new TimeSpec();
        long[] ep = new long[1];
        MessageElement m = this.innerwire.getInValue(ts, ep);
        Object data = RobotRaconteurNode.s().unpackVarTypeDispose(m);
        return (T)data;
    }

    private Vector<Action3<T, TimeSpec, Long>> wirelisteners = new Vector<Action3<T, TimeSpec, Long>>();
    /**
     * Add a listener invoked when the InValue has changed.
     *
     * <p>The listener receives the new value, the value's {@code TimeSpec} timestamp, and the
     * client endpoint ID.</p>
     *
     * @param listener the listener to add
     */
    public void addInValueListener(Action3<T, TimeSpec, Long> listener)
    {
        synchronized (wirelisteners)
        {
            wirelisteners.add(listener);
        }
    }
    /**
     * Remove a listener previously added with {@link #addInValueListener(Action3)}.
     *
     * @param listener the listener to remove
     */
    public void removeInValueListener(Action3<T, TimeSpec, Long> listener)
    {
        synchronized (wirelisteners)
        {
            wirelisteners.remove(listener);
        }
    }

    private void fireInValueListener(T value, TimeSpec ts, Long ep)
    {
        synchronized (wirelisteners)
        {
            for (Enumeration<Action3<T, TimeSpec, Long>> e = wirelisteners.elements(); e.hasMoreElements();)
            {
                Action3<T, TimeSpec, Long> ee = e.nextElement();
                ee.action(value, ts, ep);
            }
        }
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
     * lifespan after reception has expired, the InValue is cleared and becomes invalid. Attempts to
     * access the InValue will result in {@code ValueNotSetException}.</p>
     *
     * <p>InValue lifespans may be used to avoid using a stale value received by the wire. If the
     * lifespan is not set, the wire will continue to return the last received value, even if the
     * value is old.</p>
     *
     * @param millis the lifespan in milliseconds, or {@code RR_VALUE_LIFESPAN_INFINITE} (-1) for an
     *        infinite lifespan
     */
    public void setInValueLifespan(int millis)
    {
        innerwire.setInValueLifespan(millis);
    }

    static class ValueChangedDirector<T> extends WrappedWireServerPokeValueDirector
    {
        WeakReference<WireUnicastReceiver<T>> cb;

        public ValueChangedDirector(WireUnicastReceiver<T> cb)
        {
            this.cb = new WeakReference<WireUnicastReceiver<T>>(cb);
        }

        @Override public void pokeValue(MessageElement el, TimeSpec ts, long ep)
        {
            try
            {
                WireUnicastReceiver<T> cb1 = this.cb.get();
                if (cb1 == null)
                    return;
                T value = (T)RobotRaconteurNode.s().unpackVarType(el);
                cb1.fireInValueListener(value, ts, ep);
            }
            finally
            {
                if (el != null)
                    el.delete();
            }
        }
    }
}
