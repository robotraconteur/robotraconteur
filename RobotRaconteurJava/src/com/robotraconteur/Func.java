package com.robotraconteur;

/**
 * Callback interface that takes no parameters and returns a value.
 *
 * <p>Robot Raconteur uses the {@code Func} family of interfaces for callbacks that must
 * return a value, such as {@code callback} members and filter or broadcaster predicates.
 * Implement it with a lambda expression, a method reference or an anonymous class.</p>
 *
 * @param <U> the return type
 */
public interface Func<U> extends java.util.EventListener
{
    /**
     * Invokes the callback and returns its result.
     *
     * @return the value returned by the callback
     */
    U func();
}
