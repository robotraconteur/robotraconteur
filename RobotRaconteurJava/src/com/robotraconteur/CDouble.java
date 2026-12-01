package com.robotraconteur;

/**
 * Complex double precision floating point number, the Java type for the Robot Raconteur
 * {@code cdouble} type.
 *
 * <p>A 128-bit complex number stored as a {@code double} real component and a {@code double}
 * imaginary component. Java has no built-in complex type, so generated code uses this class for
 * {@code cdouble} scalar fields, properties, function parameters and return values. Arrays of
 * {@code cdouble} are stored as Java arrays {@code CDouble[]}, and a {@code cdouble[*]}
 * multidimensional array is a {@link MultiDimArray} whose {@link MultiDimArray#array} is a
 * {@code CDouble[]}. The single precision version is {@link CSingle}.</p>
 *
 * <p>The class is mutable and provides no arithmetic operations.</p>
 */
public class CDouble
{
    /**
     * The real component.
     */
    public double real;
    /**
     * The imaginary component.
     */
    public double imag;

    /**
     * Constructs a new {@code cdouble} value.
     *
     * @param real the real component
     * @param imag the imaginary component
     */
    public CDouble(double real, double imag)
    {
        this.real = real;
        this.imag = imag;
    }

    /**
     * Compares this complex number with another object.
     *
     * <p>Returns {@code true} only if {@code obj} is a {@code CDouble} and both components are
     * equal when compared with the {@code ==} operator. As a result, a value with a NaN component
     * is never equal to anything. This class does not override {@code hashCode()}, so do not use it
     * as a key in hash based collections.</p>
     *
     * @param obj the object to compare with
     * @return {@code true} if {@code obj} is a {@code CDouble} with the same real and imaginary
     *     components
     */
    @Override public boolean equals(Object obj)
    {
        if (obj instanceof CDouble)
        {
            CDouble obj1 = (CDouble)obj;
            return this.real == obj1.real && this.imag == obj1.imag;
        }
        return false;
    }

    // Consistent with equals, which compares with ==: 0.0 and -0.0 are equal, so they must hash the same
    @Override public int hashCode()
    {
        return 31 * Double.hashCode(real == 0.0 ? 0.0 : real) + Double.hashCode(imag == 0.0 ? 0.0 : imag);
    }
}
