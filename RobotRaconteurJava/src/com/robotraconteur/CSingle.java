package com.robotraconteur;

/**
 * Complex single precision floating point number, the Java type for the Robot Raconteur
 * {@code csingle} type.
 *
 * <p>A 64-bit complex number stored as a {@code float} real component and a {@code float} imaginary
 * component. Java has no built-in complex type, so generated code uses this class for
 * {@code csingle} scalar fields, properties, function parameters and return values. Arrays of
 * {@code csingle} are stored as Java arrays {@code CSingle[]}, and a {@code csingle[*]}
 * multidimensional array is a {@link MultiDimArray} whose {@link MultiDimArray#array} is a
 * {@code CSingle[]}. The double precision version is {@link CDouble}.</p>
 *
 * <p>The class is mutable and provides no arithmetic operations.</p>
 */
public class CSingle
{
    /**
     * The real component.
     */
    public float real;
    /**
     * The imaginary component.
     */
    public float imag;

    /**
     * Constructs a new {@code csingle} value.
     *
     * @param real the real component
     * @param imag the imaginary component
     */
    public CSingle(float real, float imag)
    {
        this.real = real;
        this.imag = imag;
    }

    /**
     * Compares this complex number with another object.
     *
     * <p>Returns {@code true} only if {@code obj} is a {@code CSingle} and both components are
     * equal when compared with the {@code ==} operator. As a result, a value with a NaN component
     * is never equal to anything. This class does not override {@code hashCode()}, so do not use it
     * as a key in hash based collections.</p>
     *
     * @param obj the object to compare with
     * @return {@code true} if {@code obj} is a {@code CSingle} with the same real and imaginary
     *     components
     */
    @Override public boolean equals(Object obj)
    {
        if (obj instanceof CSingle)
        {
            CSingle obj1 = (CSingle)obj;
            return this.real == obj1.real && this.imag == obj1.imag;
        }
        return false;
    }

    // Consistent with equals, which compares with ==: 0.0f and -0.0f are equal, so they must hash the same
    @Override public int hashCode()
    {
        return 31 * Float.hashCode(real == 0.0f ? 0.0f : real) + Float.hashCode(imag == 0.0f ? 0.0f : imag);
    }
}
