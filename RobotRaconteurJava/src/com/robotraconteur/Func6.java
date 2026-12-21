package com.robotraconteur;

/**
 * Callback interface that takes six parameters and returns a value.
 *
 * <p>Robot Raconteur uses the {@code Func} family of interfaces for callbacks that must
 * return a value, such as {@code callback} members and filter or broadcaster predicates.
 * Implement it with a lambda expression, a method reference or an anonymous class.</p>
 *
 * @param <T1> the type of the first parameter
 * @param <T2> the type of the second parameter
 * @param <T3> the type of the third parameter
 * @param <T4> the type of the fourth parameter
 * @param <T5> the type of the fifth parameter
 * @param <T6> the type of the sixth parameter
 * @param <U> the return type
 */
public interface Func6<T1, T2, T3, T4, T5, T6, U> extends java.util.EventListener
{
    /**
     * Invokes the callback with the supplied arguments and returns its result.
     *
     * @param p1 the first argument
     * @param p2 the second argument
     * @param p3 the third argument
     * @param p4 the fourth argument
     * @param p5 the fifth argument
     * @param p6 the sixth argument
     * @return the value returned by the callback
     */
    U func(T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6);
}
