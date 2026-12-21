package com.robotraconteur;

/**
 * Callback interface that takes no parameters and returns no value.
 *
 * <p>Robot Raconteur uses the {@code Action} family of interfaces for callbacks, event
 * listeners and asynchronous operation handlers. Implement it with a lambda expression,
 * a method reference or an anonymous class.</p>
 */
public interface Action extends java.util.EventListener
{
    /**
     * Invokes the callback.
     */
    void action();
}
