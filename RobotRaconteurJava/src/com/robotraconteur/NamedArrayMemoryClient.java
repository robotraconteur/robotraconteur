package com.robotraconteur;

import java.lang.reflect.Array;
import java.math.BigInteger;

/**
 * Client side implementation of {@link NamedArrayMemory}.
 *
 * <p>This is the client-side implementation returned by the generated stub for a {@code memory}
 * member. Requests are proxied to the service, and large requests are broken up to avoid the
 * message size limit of the transport. It cannot be attached to a local array.</p>
 *
 * @param <T> the Java array type of the memory
 */
public class NamedArrayMemoryClient<T> extends NamedArrayMemory<T>
{

    WrappedNamedArrayMemoryClient innerclient;

    class bufferdirector extends WrappedNamedArrayMemoryClientBuffer
    {
        T buffer;

        public bufferdirector(T buffer)
        {
            this.buffer = buffer;
        }

        @Override
        public void unpackReadResult(MessageElementNestedElementList res, java.math.BigInteger bufferpos,
                                     java.math.BigInteger count)
        {
            try
            {
                T res1 = (T)RobotRaconteurNode.s().unpackStructureDispose(res);
                // The reply comes from the service: it must hold exactly the requested elements
                if (res1 == null || Array.getLength(res1) != count.longValue())
                    throw new DataTypeException("Invalid memory read return");
                System.arraycopy(res1, 0, buffer, bufferpos.intValue(), count.intValue());
            }
            catch (Exception e)
            {
                MessageEntry merr = new MessageEntry();
                RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
                RRDirectorExceptionHelper.setError(merr, RRDirectorExceptionHelper.exceptionToStackTraceString(e));
                merr.delete();
            }
        }

        @Override
        public MessageElementNestedElementList packWriteRequest(java.math.BigInteger bufferpos,
                                                                java.math.BigInteger count)
        {
            T buffer3;
            if ((long)Array.getLength(buffer) == count.longValue())
            {
                buffer3 = buffer;
            }
            else
            {
                buffer3 = (T)Array.newInstance(buffer.getClass().getComponentType(), count.intValue());
                System.arraycopy(buffer, bufferpos.intValue(), buffer3, 0, count.intValue());
            }
            return (MessageElementNestedElementList)RobotRaconteurNode.s().packStructure(buffer3);
        }
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerclient the wrapped native memory client
     */
    public NamedArrayMemoryClient(WrappedNamedArrayMemoryClient innerclient)
    {
        this.innerclient = innerclient;
    }

    /**
     * Not valid for memory clients.
     *
     * @param memory ignored
     * @throws IllegalStateException always
     */
    @Override public void attach(T memory)
    {
        throw new IllegalStateException("Invalid for memory client");
    }

    MemberDefinition_Direction direction()
    {
        return innerclient.direction();
    }

    /**
     * Return the length of the array memory.
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @return the number of elements in the memory
     */
    @Override public long length()
    {
        return innerclient.length().longValue();
    }

    /**
     * Read a segment from an array memory.
     *
     * <p>Read a segment of an array memory into a supplied buffer array. The start positions and
     * length of the read are specified.</p>
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @param memorypos the start index in the memory array to read
     * @param buffer the buffer to receive the read data
     * @param bufferpos the start index in the buffer to write the data
     * @param count the number of array elements to read
     */
    @Override public void read(long memorypos, T buffer, long bufferpos, long count)
    {
        bufferdirector buffer1 = new bufferdirector(buffer);
        try
        {
            innerclient.read(BigInteger.valueOf(memorypos), buffer1, BigInteger.valueOf(bufferpos),
                             BigInteger.valueOf(count));
        }
        finally
        {
            buffer1.finalize();
        }
    }

    /**
     * Write a segment to an array memory.
     *
     * <p>Writes a segment to an array memory from a supplied buffer array. The start positions and
     * length of the write are specified.</p>
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @param memorypos the start index in the memory array to write
     * @param buffer the buffer to write the data from
     * @param bufferpos the start index in the buffer to read the data
     * @param count the number of array elements to write
     */
    @Override public void write(long memorypos, T buffer, long bufferpos, long count)
    {
        bufferdirector buffer1 = new bufferdirector(buffer);
        try
        {
            innerclient.write(BigInteger.valueOf(memorypos), buffer1, BigInteger.valueOf(bufferpos),
                              BigInteger.valueOf(count));
        }
        finally
        {
            buffer1.finalize();
        }
    }
}
