package com.robotraconteur;

/**
 * Callback interface that takes sixteen parameters and returns no value.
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
 * @param <T3> the type of the third parameter
 * @param <T4> the type of the fourth parameter
 * @param <T5> the type of the fifth parameter
 * @param <T6> the type of the sixth parameter
 * @param <T7> the type of the seventh parameter
 * @param <T8> the type of the eighth parameter
 * @param <T9> the type of the ninth parameter
 * @param <T10> the type of the tenth parameter
 * @param <T11> the type of the eleventh parameter
 * @param <T12> the type of the twelfth parameter
 * @param <T13> the type of the thirteenth parameter
 * @param <T14> the type of the fourteenth parameter
 * @param <T15> the type of the fifteenth parameter
 * @param <T16> the type of the sixteenth parameter
 */
public interface Action16<T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15, T16>
    extends java.util.EventListener
{
    /**
     * Invokes the callback with the supplied arguments.
     *
     * @param p1 the first argument
     * @param p2 the second argument
     * @param p3 the third argument
     * @param p4 the fourth argument
     * @param p5 the fifth argument
     * @param p6 the sixth argument
     * @param p7 the seventh argument
     * @param p8 the eighth argument
     * @param p9 the ninth argument
     * @param p10 the tenth argument
     * @param p11 the eleventh argument
     * @param p12 the twelfth argument
     * @param p13 the thirteenth argument
     * @param p14 the fourteenth argument
     * @param p15 the fifteenth argument
     * @param p16 the sixteenth argument
     */
    void action(T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7, T8 p8, T9 p9, T10 p10, T11 p11, T12 p12, T13 p13,
                T14 p14, T15 p15, T16 p16);
}
