package com.robotraconteur;

/**
 * Scalar Robot Raconteur {@code uint8} value (8-bit unsigned integer).
 *
 * <p>Java has no unsigned integer types, so this class wraps the value in the signed {@code byte}
 * field {@link #value}. The field holds the same 8 bits as the unsigned number (a two's complement
 * reinterpretation). Values from 0 to 127 read back unchanged. Larger values, up to 255, appear as
 * negative numbers. To read the unsigned value, use {@code value & 0xFF}.</p>
 *
 * <p>Generated code uses this type for {@code uint8} scalar fields, properties, function parameters
 * and return values. Arrays of {@code uint8} use {@link UnsignedBytes}. Inside a {@code varvalue},
 * a scalar is sent as a single element array; {@link #array()},
 * {@link DataTypeUtil#arrayFromScalar(Object)} and {@link DataTypeUtil#scalarFromArray(Object)}
 * convert between the two forms.</p>
 */
public class UnsignedByte
{
    /**
     * The raw 8 bits of the unsigned value, stored in a signed {@code byte}.
     *
     * <p>Values greater than 127 appear negative. Use {@code value & 0xFF} to read the unsigned
     * value.</p>
     */
    public byte value;

    /**
     * Constructs a value of zero.
     */
    public UnsignedByte()
    {
        this.value = 0;
    }

    /**
     * Constructs a value from its raw 8-bit representation.
     *
     * <p>The bits are stored unchanged. For example, {@code new UnsignedByte((byte)200)} stores the
     * unsigned number 200.</p>
     *
     * @param value the raw bits of the unsigned value, stored in a signed {@code byte}
     */
    public UnsignedByte(byte value)
    {
        this.value = value;
    }

    /**
     * Converts this scalar to a single element {@link UnsignedBytes} array.
     *
     * @return a new array of length 1 containing this value
     */
    public UnsignedBytes array()
    {
        return new UnsignedBytes(new byte[] {value});
    }
}
