package com.robotraconteur;

/**
 * Scalar Robot Raconteur {@code uint16} value (16-bit unsigned integer).
 *
 * <p>Java has no unsigned integer types, so this class wraps the value in the signed {@code short}
 * field {@link #value}. The field holds the same 16 bits as the unsigned number (a two's complement
 * reinterpretation). Values from 0 to 32767 read back unchanged. Larger values, up to 65535, appear
 * as negative numbers. To read the unsigned value, use {@code value & 0xFFFF}.</p>
 *
 * <p>Generated code uses this type for {@code uint16} scalar fields, properties, function
 * parameters and return values. Arrays of {@code uint16} use {@link UnsignedShorts}. Inside a
 * {@code varvalue}, a scalar is sent as a single element array; {@link #array()},
 * {@link DataTypeUtil#arrayFromScalar(Object)} and {@link DataTypeUtil#scalarFromArray(Object)}
 * convert between the two forms.</p>
 */
public class UnsignedShort
{
    /**
     * The raw 16 bits of the unsigned value, stored in a signed {@code short}.
     *
     * <p>Values greater than 32767 appear negative. Use {@code value & 0xFFFF} to read the unsigned
     * value.</p>
     */
    public short value;

    /**
     * Constructs a value of zero.
     */
    public UnsignedShort()
    {
        this.value = 0;
    }

    /**
     * Constructs a value from its raw 16-bit representation.
     *
     * <p>The bits are stored unchanged. For example, {@code new UnsignedShort((short)50000)} stores
     * the unsigned number 50000.</p>
     *
     * @param value the raw bits of the unsigned value, stored in a signed {@code short}
     */
    public UnsignedShort(short value)
    {
        this.value = value;
    }

    /**
     * Converts this scalar to a single element {@link UnsignedShorts} array.
     *
     * @return a new array of length 1 containing this value
     */
    public UnsignedShorts array()
    {
        return new UnsignedShorts(new short[] {value});
    }
}
