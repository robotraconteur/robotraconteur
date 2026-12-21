package com.robotraconteur;

/**
 * Array of Robot Raconteur {@code uint8} values (8-bit unsigned integers).
 *
 * <p>Java has no unsigned integer types, so this class wraps the elements in the signed
 * {@code byte[]} field {@link #value}. Each element holds the same 8 bits as the unsigned number (a
 * two's complement reinterpretation). Elements greater than 127 appear as negative numbers. To read
 * the unsigned value of element {@code i}, use {@code value[i] & 0xFF}.</p>
 *
 * <p>Generated code uses this type for {@code uint8[]} fields, properties, function parameters and
 * return values. It is also the {@link MultiDimArray#array} storage type of a {@code uint8[*]}
 * multidimensional array. Scalar values use {@link UnsignedByte}.</p>
 */
public class UnsignedBytes
{
    /**
     * The array data. Each element holds the raw 8 bits of an unsigned value in a signed
     * {@code byte}.
     */
    public byte[] value;

    /**
     * Constructs an array that wraps an existing Java array.
     *
     * <p>The array is not copied. Each element holds the raw bits of an unsigned value.</p>
     *
     * @param value the array to wrap
     */
    public UnsignedBytes(byte[] value)
    {
        this.value = value;
    }

    /**
     * Constructs a zero-filled array.
     *
     * @param size the number of elements
     */
    public UnsignedBytes(int size)
    {
        this.value = new byte[size];
    }

    /**
     * Returns one element as a {@link UnsignedByte} scalar.
     *
     * <p>The returned object holds a copy of the element, so changing it does not change this
     * array.</p>
     *
     * @param i the index of the element
     * @return a new scalar containing the element at index {@code i}
     * @throws ArrayIndexOutOfBoundsException if {@code i} is out of range
     */
    public UnsignedByte get(int i)
    {
        return new UnsignedByte(this.value[i]);
    }
}
