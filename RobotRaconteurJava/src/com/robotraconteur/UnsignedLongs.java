package com.robotraconteur;

/**
 * Array of Robot Raconteur {@code uint64} values (64-bit unsigned integers).
 *
 * <p>Java has no unsigned integer types, so this class wraps the elements in the signed
 * {@code long[]} field {@link #value}. Each element holds the same 64 bits as the unsigned number
 * (a two's complement reinterpretation). Elements greater than 9223372036854775807 appear as
 * negative numbers. To read the unsigned value of element {@code i}, use
 * {@code Long.toUnsignedString(value[i])} or {@code java.math.BigInteger}.</p>
 *
 * <p>Generated code uses this type for {@code uint64[]} fields, properties, function parameters and
 * return values. It is also the {@link MultiDimArray#array} storage type of a {@code uint64[*]}
 * multidimensional array. Scalar values use {@link UnsignedLong}.</p>
 */
public class UnsignedLongs
{
    /**
     * The array data. Each element holds the raw 64 bits of an unsigned value in a signed
     * {@code long}.
     */
    public long[] value;
    /**
     * Constructs an array that wraps an existing Java array.
     *
     * <p>The array is not copied. Each element holds the raw bits of an unsigned value.</p>
     *
     * @param value the array to wrap
     */
    public UnsignedLongs(long[] value)
    {
        this.value = value;
    }

    /**
     * Constructs a zero-filled array.
     *
     * @param size the number of elements
     */
    public UnsignedLongs(int size)
    {
        this.value = new long[size];
    }

    /**
     * Returns one element as a {@link UnsignedLong} scalar.
     *
     * <p>The returned object holds a copy of the element, so changing it does not change this
     * array.</p>
     *
     * @param i the index of the element
     * @return a new scalar containing the element at index {@code i}
     * @throws ArrayIndexOutOfBoundsException if {@code i} is out of range
     */
    public UnsignedLong get(int i)
    {
        return new UnsignedLong(this.value[i]);
    }
}
