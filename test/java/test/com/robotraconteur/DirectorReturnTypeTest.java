package com.robotraconteur;

import java.lang.reflect.Method;

// A director upcall that returns only the native pointer of a Java object leaves the object unreachable, so a garbage
// collection can free the native object before C++ copies the value. All upcalls must return the object itself
public class DirectorReturnTypeTest
{
    static boolean hasNativePointer(Class<?> c)
    {
        try
        {
            c.getDeclaredMethod("getCPtr", c);
            return true;
        }
        catch (NoSuchMethodException e)
        {
            return false;
        }
    }

    public static void run() throws Exception
    {
        int checked = 0;
        StringBuilder errors = new StringBuilder();
        for (Method upcall : RobotRaconteurJavaJNI.class.getDeclaredMethods())
        {
            if (!upcall.getName().startsWith("SwigDirector_"))
                continue;
            Class<?> director = upcall.getParameterTypes()[0];
            String name = upcall.getName().substring(("SwigDirector_" + director.getSimpleName() + "_").length());
            for (Method m : director.getDeclaredMethods())
            {
                Class<?> ret = m.getReturnType();
                if (!m.getName().equals(name) || !hasNativePointer(ret))
                    continue;
                // Memory directors are returned by pointer and kept alive by RRObjectHeap
                if (ret.getSimpleName().endsWith("MemoryDirector"))
                    continue;
                checked++;
                if (upcall.getReturnType() != ret)
                    errors.append("\n  ").append(upcall.getName()).append(" returns ").append(upcall.getReturnType());
            }
        }
        if (errors.length() > 0)
            throw new RuntimeException("Director upcalls do not return the Java object:" + errors);
        if (checked == 0)
            throw new RuntimeException("No director upcalls checked");
        System.out.println("Checked " + checked + " director upcalls");
    }
}
