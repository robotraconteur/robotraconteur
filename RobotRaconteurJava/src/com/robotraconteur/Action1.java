package com.robotraconteur;

/**
 * Callback interface that takes one parameter and returns no value.
 *
 * <p>Robot Raconteur uses the {@code Action} family of interfaces for callbacks, event
 * listeners and asynchronous operation handlers. Implement it with a lambda expression,
 * a method reference or an anonymous class.</p>
 *
 * <p>When used as the handler of an asynchronous operation, the last parameter is
 * normally a {@code RuntimeException}. It is {@code null} if the operation succeeded,
 * and holds the error if it failed. Any parameters before it carry the result.</p>
 *
 * @param <T1> the type of the first parameter
 */
public interface Action1<T1> extends java.util.EventListener
{
    /**
     * Invokes the callback with the supplied arguments.
     *
     * @param p1 the first argument
     */
    void action(T1 p1);
}
