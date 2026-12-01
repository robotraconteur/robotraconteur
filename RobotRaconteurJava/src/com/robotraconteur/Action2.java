package com.robotraconteur;

/**
 * Callback interface that takes two parameters and returns no value.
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
 * @param <T2> the type of the second parameter
 */
public interface Action2<T1, T2> extends java.util.EventListener
{
    /**
     * Invokes the callback with the supplied arguments.
     *
     * @param p1 the first argument
     * @param p2 the second argument
     */
    void action(T1 p1, T2 p2);
}
