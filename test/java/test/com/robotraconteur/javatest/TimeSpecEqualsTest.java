package com.robotraconteur.javatest;

import com.robotraconteur.*;
import java.util.HashSet;

// TimeSpec had only equals(TimeSpec) (the renamed operator==), an overload, so equal values compared unequal through
// Object references and could not be found in hash maps and sets.
public class TimeSpecEqualsTest
{
    public static void run()
    {
        TimeSpec a = new TimeSpec(1234, 5678);
        TimeSpec b = new TimeSpec(1234, 5678);
        Object ob = b;
        RRAssert.isTrue(a.equals(ob));
        RRAssert.isTrue(a.hashCode() == b.hashCode());
        RRAssert.isTrue(!a.equals((Object) new TimeSpec(1234, 5679)));
        RRAssert.isTrue(!a.equals((Object) "1234"));

        HashSet<TimeSpec> s = new HashSet<TimeSpec>();
        s.add(a);
        RRAssert.isTrue(s.contains(b));
    }
}
