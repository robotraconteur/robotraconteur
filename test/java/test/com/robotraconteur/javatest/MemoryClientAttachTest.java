package com.robotraconteur.javatest;

import com.robotraconteur.*;

// A memory client cannot attach local memory: attach must throw, as NamedArrayMemoryClient and PodArrayMemoryClient
// do. ArrayMemoryClient and MultiDimArrayMemoryClient did not override attach, and NamedMultiDimArrayMemoryClient and
// PodMultiDimArrayMemoryClient declared "Attach" (which overrides nothing), so attach silently stored an array the
// client never uses.
public class MemoryClientAttachTest
{
    private static void expectInvalid(Runnable r, String what)
    {
        try
        {
            r.run();
        }
        catch (IllegalStateException e)
        {
            return;
        }
        throw new RuntimeException(what + ".attach did not throw");
    }

    public static void run()
    {
        expectInvalid(() -> new ArrayMemoryClient<double[]>(null).attach(null), "ArrayMemoryClient");
        expectInvalid(() -> new MultiDimArrayMemoryClient<double[]>(null).attach(null), "MultiDimArrayMemoryClient");
        expectInvalid(() -> new NamedArrayMemoryClient<Object>(null).attach(null), "NamedArrayMemoryClient");
        expectInvalid(()
                          -> new NamedMultiDimArrayMemoryClient<Object>(null).attach((NamedMultiDimArray)null),
                      "NamedMultiDimArrayMemoryClient");
        expectInvalid(() -> new PodArrayMemoryClient<Object>(null).attach(null), "PodArrayMemoryClient");
        expectInvalid(()
                          -> new PodMultiDimArrayMemoryClient<Object>(null).attach((PodMultiDimArray)null),
                      "PodMultiDimArrayMemoryClient");
    }
}
