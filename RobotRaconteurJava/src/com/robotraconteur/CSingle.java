package com.robotraconteur;

public class CSingle
{
    public float real;
    public float imag;

    public CSingle(float real, float imag)
    {
        this.real = real;
        this.imag = imag;
    }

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
