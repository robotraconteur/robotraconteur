package com.robotraconteur;

/**
 * Array of Robot Raconteur {@code uint16} values (16-bit unsigned integers).
 *
 * <p>Java has no unsigned integer types, so this class wraps the elements in the signed
 * {@code short[]} field {@link #value}. Each element holds the same 16 bits as the unsigned number
 * (a two's complement reinterpretation). Elements greater than 32767 appear as negative numbers. To
 * read the unsigned value of element {@code i}, use {@code value[i] & 0xFFFF}.</p>
 *
 * <p>Generated code uses this type for {@code uint16[]} fields, properties, function parameters and
 * return values. It is also the {@link MultiDimArray#array} storage type of a {@code uint16[*]}
 * multidimensional array. Scalar values use {@link UnsignedShort}.</p>
 */
public class UnsignedShorts
{
    /**
     * The array data. Each element holds the raw 16 bits of an unsigned value in a signed
     * {@code short}.
     */
    public short[] value;
    /**
     * Constructs an array that wraps an existing Java array.
     *
     * <p>The array is not copied. Each element holds the raw bits of an unsigned value.</p>
     *
     * @param value the array to wrap
     */
    public UnsignedShorts(short[] value)
    {
        this.value = value;
    }

    /**
     * Constructs a zero-filled array.
     *
     * @param size the number of elements
     */
    public UnsignedShorts(int size)
    {
        this.value = new short[size];
    }

    /**
     * Returns one element as a {@link UnsignedShort} scalar.
     *
     * <p>The returned object holds a copy of the element, so changing it does not change this
     * array.</p>
     *
     * @param i the index of the element
     * @return a new scalar containing the element at index {@code i}
     * @throws ArrayIndexOutOfBoundsException if {@code i} is out of range
     */
    public UnsignedShort get(int i)
    {
        return new UnsignedShort(this.value[i]);
    }
}
