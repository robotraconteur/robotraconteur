package com.robotraconteur;

//----------------------------------------------------------------------------------------
//	Copyright  2007 - 2012 Tangible Software Solutions Inc.
//	This class can be used by anyone provided that the copyright notice remains intact.
//
//	This class is used to simulate the ability to pass arguments by reference in Java.
//----------------------------------------------------------------------------------------
/**
 * Holder that simulates passing an argument by reference.
 *
 * <p>Java has no {@code out} or {@code ref} parameters. A method that needs to return an extra
 * value can take a {@code RefObject} and write the value into {@link #argvalue}, where the caller
 * reads it after the call. This helper comes from the automatic C# to Java conversion of the
 * library; the public Robot Raconteur API does not currently use it.</p>
 *
 * @param <T> the type of the value held
 */
public final class RefObject<T>
{
    /**
     * The value held by this object. Read or replace it directly.
     */
    public T argvalue;
    /**
     * Constructs a holder with an initial value.
     *
     * @param refarg the initial value, which may be {@code null}
     */
    public RefObject(T refarg)
    {
        argvalue = refarg;
    }
}
