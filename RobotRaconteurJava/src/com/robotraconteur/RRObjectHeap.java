package com.robotraconteur;

import java.security.KeyException;

public class RRObjectHeap
{
    static class RRObjectHeap_support extends RRNativeObjectHeapSupport
    {
        @Override public void deleteObject_i(int id)
        {
            RRObjectHeap.deleteObject(id);
        }
    }

    public static java.util.HashMap<Integer, Object> objects = new java.util.HashMap<Integer, Object>();
    public static int objectcount = 0;

    static RRObjectHeap_support support;

    static
    {
        // Pool threads keep releasing directors while the JVM exits, and the C runtime then destroys the static
        // native objects they use. Drop the support first, as shutdown() does; otherwise a program that exits without
        // RobotRaconteurNode.s().shutdown() crashes.
        try
        {
            Runtime.getRuntime().addShutdownHook(new Thread() {
                @Override public void run()
                {
                    RRNativeObjectHeapSupport.set_Support(null);
                }
            });
            support = new RRObjectHeap_support();
            RRNativeObjectHeapSupport.set_Support(support);
        }
        catch (IllegalStateException e)
        {
            // The JVM is already exiting
        }
    }

    public static int addObject(Object o)
    {
        synchronized (objects)
        {
            if (objectcount > Integer.MAX_VALUE - 10)
                objectcount = 0;
            objectcount++;
            while (objects.containsKey(objectcount))
                objectcount++;
            int i = objectcount;
            objects.put(i, o);
            return i;
        }
    }

    public static void deleteObject(int id)
    {
        synchronized (objects)
        {
            try
            {

                objects.remove(id);
            }
            catch (java.lang.Exception e)
            {}
        }
    }

    public static Object getObject(int id)
    {
        synchronized (objects)
        {
            Object o = objects.get(id);
            if (o == null)
                throw new RuntimeException("Object not found");
            return o;
        }
    }
}
