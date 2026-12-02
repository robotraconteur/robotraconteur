package com.robotraconteur.javatest;

import com.robotraconteur.*;
import java.util.HashSet;

// CDouble and CSingle override equals without hashCode, so equal values had different hash codes and were not found
// in hash maps and sets.
public class ComplexHashCodeTest
{
    public static void run()
    {
        RRAssert.isTrue(new CDouble(1.5, -2.5).hashCode() == new CDouble(1.5, -2.5).hashCode());
        RRAssert.isTrue(new CDouble(0.0, 1.0).equals(new CDouble(-0.0, 1.0)));
        RRAssert.isTrue(new CDouble(0.0, 1.0).hashCode() == new CDouble(-0.0, 1.0).hashCode());
        HashSet<CDouble> sd = new HashSet<CDouble>();
        sd.add(new CDouble(3.0, 4.0));
        RRAssert.isTrue(sd.contains(new CDouble(3.0, 4.0)));

        RRAssert.isTrue(new CSingle(1.5f, -2.5f).hashCode() == new CSingle(1.5f, -2.5f).hashCode());
        RRAssert.isTrue(new CSingle(0.0f, 1.0f).hashCode() == new CSingle(-0.0f, 1.0f).hashCode());
        HashSet<CSingle> ss = new HashSet<CSingle>();
        ss.add(new CSingle(3.0f, 4.0f));
        RRAssert.isTrue(ss.contains(new CSingle(3.0f, 4.0f)));
    }
}
