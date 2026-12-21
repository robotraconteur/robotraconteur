package com.robotraconteur;

/**
 * Service object monitor lock notification.
 *
 * <p>Service objects must implement {@code IRobotRaconteurMonitorObject} for monitor locking to function. Services
 * call {@link #robotRaconteurMonitorEnter()} or {@link #robotRaconteurMonitorEnter(int)} to request the lock, and
 * call {@link #robotRaconteurMonitorExit()} to release the monitor lock. {@code robotRaconteurMonitorEnter()} should
 * block until a thread-exclusive lock can be established.</p>
 */
public interface IRobotRaconteurMonitorObject
{
    /**
     * Request a thread-exclusive lock without timeout. May block until the lock can be established.
     */
    void robotRaconteurMonitorEnter();

    /**
     * Request a thread-exclusive lock with timeout. May block until the lock can be established, up to the specified
     * timeout.
     *
     * @param timeout Lock request timeout in milliseconds
     */
    void robotRaconteurMonitorEnter(int timeout);

    /**
     * Release the thread-exclusive monitor lock.
     */
    void robotRaconteurMonitorExit();
}
