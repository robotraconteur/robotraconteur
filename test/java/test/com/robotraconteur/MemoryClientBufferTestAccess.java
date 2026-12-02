package com.robotraconteur;

import java.math.BigInteger;

// Test access to the package-private buffer directors of the pod and namedarray memory clients: feed
// unpackReadResult a reply as if it came from the service and report whether it was rejected
public class MemoryClientBufferTestAccess
{
    static boolean takeError()
    {
        boolean err = RRDirectorExceptionHelper.isErrorPending();
        RRDirectorExceptionHelper.reset();
        return err;
    }

    public static <T> boolean podArrayReadRejected(T buffer, Object reply, long count)
    {
        PodArrayMemoryClient<T> c = new PodArrayMemoryClient<T>(null);
        PodArrayMemoryClient<T>.bufferdirector d = c.new bufferdirector(buffer);
        MessageElementNestedElementList res =
            (MessageElementNestedElementList)RobotRaconteurNode.s().packStructure(reply);
        RRDirectorExceptionHelper.reset();
        d.unpackReadResult(res, BigInteger.ZERO, BigInteger.valueOf(count));
        return takeError();
    }

    public static <T> boolean namedArrayReadRejected(T buffer, Object reply, long count)
    {
        NamedArrayMemoryClient<T> c = new NamedArrayMemoryClient<T>(null);
        NamedArrayMemoryClient<T>.bufferdirector d = c.new bufferdirector(buffer);
        MessageElementNestedElementList res =
            (MessageElementNestedElementList)RobotRaconteurNode.s().packStructure(reply);
        RRDirectorExceptionHelper.reset();
        d.unpackReadResult(res, BigInteger.ZERO, BigInteger.valueOf(count));
        return takeError();
    }

    public static <T> boolean podMultiDimArrayReadRejected(PodMultiDimArray buffer, PodMultiDimArray reply,
                                                           long[] count)
    {
        PodMultiDimArrayMemoryClient<T> c = new PodMultiDimArrayMemoryClient<T>(null);
        PodMultiDimArrayMemoryClient<T>.bufferdirector d = c.new bufferdirector(buffer);
        MessageElementNestedElementList res =
            (MessageElementNestedElementList)RobotRaconteurNode.s().packStructure(reply);
        vector_uint64_t bufferpos = new vector_uint64_t();
        vector_uint64_t count1 = new vector_uint64_t();
        for (long v : count)
        {
            bufferpos.add(BigInteger.ZERO);
            count1.add(BigInteger.valueOf(v));
        }
        RRDirectorExceptionHelper.reset();
        d.unpackReadResult(res, bufferpos, count1);
        return takeError();
    }
}
