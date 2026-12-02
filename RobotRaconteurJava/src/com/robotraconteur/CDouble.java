package com.robotraconteur;

public class CDouble
{
    public double real;
    public double imag;

    public CDouble(double real, double imag)
    {
        this.real = real;
        this.imag = imag;
    }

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
