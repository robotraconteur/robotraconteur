package com.robotraconteur;

/**
 * Callback interface that takes one parameter and returns a value.
 *
 * <p>Robot Raconteur uses the {@code Func} family of interfaces for callbacks that must
 * return a value, such as {@code callback} members and filter or broadcaster predicates.
 * Implement it with a lambda expression, a method reference or an anonymous class.</p>
 *
 * @param <T1> the type of the first parameter
 * @param <U> the return type
 */
public interface Func1<T1, U> extends java.util.EventListener
{
    /**
     * Invokes the callback with the supplied arguments and returns its result.
     *
     * @param p1 the first argument
     * @return the value returned by the callback
     */
    U func(T1 p1);
}
