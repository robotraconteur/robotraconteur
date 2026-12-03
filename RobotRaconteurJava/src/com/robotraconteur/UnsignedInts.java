package com.robotraconteur;

/**
 * Array of Robot Raconteur {@code uint32} values (32-bit unsigned integers).
 *
 * <p>Java has no unsigned integer types, so this class wraps the elements in the signed
 * {@code int[]} field {@link #value}. Each element holds the same 32 bits as the unsigned number (a
 * two's complement reinterpretation). Elements greater than 2147483647 appear as negative numbers.
 * To read the unsigned value of element {@code i}, use {@code value[i] & 0xFFFFFFFFL} or
 * {@code Integer.toUnsignedLong(value[i])}.</p>
 *
 * <p>Generated code uses this type for {@code uint32[]} fields, properties, function parameters and
 * return values. It is also the {@link MultiDimArray#array} storage type of a {@code uint32[*]}
 * multidimensional array. Scalar values use {@link UnsignedInt}.</p>
 */
public class UnsignedInts
{
    /**
     * The array data. Each element holds the raw 32 bits of an unsigned value in a signed
     * {@code int}.
     */
    public int[] value;
    /**
     * Constructs an array that wraps an existing Java array.
     *
     * <p>The array is not copied. Each element holds the raw bits of an unsigned value.</p>
     *
     * @param value the array to wrap
     */
    public UnsignedInts(int[] value)
    {
        this.value = value;
    }

    /**
     * Constructs a zero-filled array.
     *
     * @param size the number of elements
     */
    public UnsignedInts(int size)
    {
        this.value = new int[size];
    }

    /**
     * Returns one element as a {@link UnsignedInt} scalar.
     *
     * <p>The returned object holds a copy of the element, so changing it does not change this
     * array.</p>
     *
     * @param i the index of the element
     * @return a new scalar containing the element at index {@code i}
     * @throws ArrayIndexOutOfBoundsException if {@code i} is out of range
     */
    public UnsignedInt get(int i)
    {
        return new UnsignedInt(this.value[i]);
    }
}
