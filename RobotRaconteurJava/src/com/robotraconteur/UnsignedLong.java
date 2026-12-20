package com.robotraconteur;

/**
 * Scalar Robot Raconteur {@code uint64} value (64-bit unsigned integer).
 *
 * <p>Java has no unsigned integer types, so this class wraps the value in the signed {@code long}
 * field {@link #value}. The field holds the same 64 bits as the unsigned number (a two's complement
 * reinterpretation). Values from 0 to 9223372036854775807 read back unchanged. Larger values, up to
 * 18446744073709551615, appear as negative numbers. To read the unsigned value, use
 * {@code Long.toUnsignedString(value)} or {@code java.math.BigInteger}.</p>
 *
 * <p>Generated code uses this type for {@code uint64} scalar fields, properties, function
 * parameters and return values. Arrays of {@code uint64} use {@link UnsignedLongs}. Inside a
 * {@code varvalue}, a scalar is sent as a single element array; {@link #array()},
 * {@link DataTypeUtil#arrayFromScalar(Object)} and {@link DataTypeUtil#scalarFromArray(Object)}
 * convert between the two forms.</p>
 */
public class UnsignedLong
{
    /**
     * The raw 64 bits of the unsigned value, stored in a signed {@code long}.
     *
     * <p>Values greater than 9223372036854775807 appear negative. Use
     * {@code Long.toUnsignedString(value)} or {@code java.math.BigInteger} to read the unsigned
     * value.</p>
     */
    public long value;
    /**
     * Constructs a value of zero.
     */
    public UnsignedLong()
    {
        this.value = 0;
    }

    /**
     * Constructs a value from its raw 64-bit representation.
     *
     * <p>The bits are stored unchanged. For example,
     * {@code new UnsignedLong(Long.parseUnsignedLong("18000000000000000000"))} stores the unsigned
     * number 18000000000000000000.</p>
     *
     * @param value the raw bits of the unsigned value, stored in a signed {@code long}
     */
    public UnsignedLong(long value)
    {
        this.value = value;
    }

    /**
     * Converts this scalar to a single element {@link UnsignedLongs} array.
     *
     * @return a new array of length 1 containing this value
     */
    public UnsignedLongs array()
    {
        return new UnsignedLongs(new long[] {value});
    }
}
