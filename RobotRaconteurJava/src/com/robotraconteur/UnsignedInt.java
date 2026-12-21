package com.robotraconteur;

/**
 * Scalar Robot Raconteur {@code uint32} value (32-bit unsigned integer).
 *
 * <p>Java has no unsigned integer types, so this class wraps the value in the signed {@code int}
 * field {@link #value}. The field holds the same 32 bits as the unsigned number (a two's complement
 * reinterpretation). Values from 0 to 2147483647 read back unchanged. Larger values, up to
 * 4294967295, appear as negative numbers. To read the unsigned value, use
 * {@code value & 0xFFFFFFFFL} or {@code Integer.toUnsignedLong(value)}.</p>
 *
 * <p>Generated code uses this type for {@code uint32} scalar fields, properties, function
 * parameters and return values. Arrays of {@code uint32} use {@link UnsignedInts}. Inside a
 * {@code varvalue}, a scalar is sent as a single element array; {@link #array()},
 * {@link DataTypeUtil#arrayFromScalar(Object)} and {@link DataTypeUtil#scalarFromArray(Object)}
 * convert between the two forms.</p>
 */
public class UnsignedInt
{
    /**
     * The raw 32 bits of the unsigned value, stored in a signed {@code int}.
     *
     * <p>Values greater than 2147483647 appear negative. Use {@code value & 0xFFFFFFFFL} or
     * {@code Integer.toUnsignedLong(value)} to read the unsigned value.</p>
     */
    public int value;

    /**
     * Constructs a value of zero.
     */
    public UnsignedInt()
    {
        this.value = 0;
    }

    /**
     * Constructs a value from its raw 32-bit representation.
     *
     * <p>The bits are stored unchanged. For example, {@code new UnsignedInt((int)3000000000L)}
     * stores the unsigned number 3000000000.</p>
     *
     * @param value the raw bits of the unsigned value, stored in a signed {@code int}
     */
    public UnsignedInt(int value)
    {
        this.value = value;
    }

    /**
     * Converts this scalar to a single element {@link UnsignedInts} array.
     *
     * @return a new array of length 1 containing this value
     */
    public UnsignedInts array()
    {
        return new UnsignedInts(new int[] {value});
    }
}
