package com.robotraconteur;

import java.lang.reflect.Array;
import java.math.BigInteger;

/**
 * Client side implementation of {@link NamedMultiDimArrayMemory}.
 *
 * <p>This is the client-side implementation returned by the generated stub for a {@code memory}
 * member. Requests are proxied to the service, and large requests are broken up to avoid the
 * message size limit of the transport. It cannot be attached to a local array.</p>
 *
 * @param <T> the Java array type of the memory
 */
public class NamedMultiDimArrayMemoryClient<T> extends NamedMultiDimArrayMemory<T>
{

    WrappedNamedMultiDimArrayMemoryClient innerclient;

    private static int[] vector_uint64_to_int(vector_uint64_t v)
    {
        int[] o = new int[v.size()];
        for (int i = 0; i < o.length; i++)
        {
            o[i] = v.get(i).intValue();
        }
        v.finalize();
        return o;
    }

    private static long[] vector_uint64_to_long(vector_uint64_t v)
    {
        long[] o = new long[v.size()];
        for (int i = 0; i < o.length; i++)
        {
            o[i] = v.get(i).longValue();
        }
        v.finalize();
        return o;
    }

    private vector_uint64_t long_to_vector_uint64(long[] v)
    {
        vector_uint64_t o = new vector_uint64_t();
        for (int i = 0; i < v.length; i++)
        {
            o.add(BigInteger.valueOf(v[i]));
        }
        return o;
    }

    class bufferdirector extends WrappedNamedMultiDimArrayMemoryClientBuffer
    {
        NamedMultiDimArray buffer;

        public bufferdirector(NamedMultiDimArray buffer)
        {
            this.buffer = buffer;
        }

        @Override
        public void unpackReadResult(MessageElementNestedElementList res, vector_uint64_t bufferpos,
                                     vector_uint64_t count)
        {
            try
            {
                NamedMultiDimArray res1 = (NamedMultiDimArray)RobotRaconteurNode.s().unpackStructure(res);
                int[] count1 = vector_uint64_to_int(count);
                // The reply comes from the service: its dimensions must be the requested count
                if (res1 == null || !java.util.Arrays.equals(res1.dims, count1))
                    throw new DataTypeException("Invalid memory read return");
                buffer.assignSubArray(vector_uint64_to_int(bufferpos), res1, new int[buffer.dims.length], count1);
            }
            catch (Exception e)
            {
                MessageEntry merr = new MessageEntry();
                RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
                RRDirectorExceptionHelper.setError(merr, RRDirectorExceptionHelper.exceptionToStackTraceString(e));
                merr.delete();
            }
            finally
            {
                res.finalize();
            }
        }

        @Override
        public MessageElementNestedElementList packWriteRequest(vector_uint64_t bufferpos, vector_uint64_t count)
        {
            int elemcount = 1;
            for (int i = 0; i < count.size(); i++)
            {
                elemcount *= count.get(i).intValue();
            }

            T o_array = (T)Array.newInstance(buffer.namedarray_array.getClass().getComponentType(), elemcount);

            int[] bufferpos1 = vector_uint64_to_int(bufferpos);
            int[] count1 = vector_uint64_to_int(count);

            NamedMultiDimArray o = new NamedMultiDimArray(count1, o_array);
            buffer.retrieveSubArray(bufferpos1, o, new int[buffer.dims.length], count1);
            return (MessageElementNestedElementList)RobotRaconteurNode.s().packStructure(o);
        }
    }

    /**
     * Internal use only; called by generated code.
     *
     * @param innerclient the wrapped native memory client
     */
    public NamedMultiDimArrayMemoryClient(WrappedNamedMultiDimArrayMemoryClient innerclient)
    {
        this.innerclient = innerclient;
    }

    /**
     * Get the direction of the memory.
     *
     * <p>Memories may be declared {@code readonly} or {@code writeonly} in the service definition
     * file. (If neither is specified, the memory is assumed to be read/write.)</p>
     *
     * @return the memory direction
     */
    public MemberDefinition_Direction direction()
    {
        return innerclient.direction();
    }

    /**
     * Not valid for memory clients.
     *
     * @param memory ignored
     * @throws IllegalStateException always
     */
    @Override public void attach(NamedMultiDimArray memory)
    {
        throw new IllegalStateException("Invalid for memory client");
    }

    /**
     * The number of dimensions in the memory array.
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @return the number of dimensions
     */
    @Override public long dimCount()
    {
        return innerclient.dimCount().longValue();
    }

    /**
     * Dimensions of the memory array.
     *
     * <p>Returns the dimensions (shape) of the memory array.</p>
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @return the dimensions of the memory array
     */
    @Override public long[] dimensions()
    {

        return vector_uint64_to_long(innerclient.dimensions());
    }

    /**
     * Read a block from a multidimensional array memory.
     *
     * <p>Read a block of a multidimensional array memory into a supplied buffer multidimensional
     * array. The start positions and count of the read are specified.</p>
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @param memorypos the start position in the memory array to read
     * @param buffer the buffer to receive the read data
     * @param bufferpos the start position in the buffer to write the data
     * @param count the count of array elements to read along each dimension
     */
    @Override public void read(long[] memorypos, NamedMultiDimArray buffer, long[] bufferpos, long[] count)
    {
        bufferdirector buffer1 = new bufferdirector(buffer);
        try
        {
            innerclient.read(long_to_vector_uint64(memorypos), buffer1, long_to_vector_uint64(bufferpos),
                             long_to_vector_uint64(count));
        }
        finally
        {
            buffer1.finalize();
        }
    }

    /**
     * Write a block to a multidimensional array memory.
     *
     * <p>Writes a block to a multidimensional array memory from a supplied buffer multidimensional
     * array. The start positions and count of the write are specified.</p>
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @param memorypos the start position in the memory array to write
     * @param buffer the buffer to write the data from
     * @param bufferpos the start position in the buffer to read the data
     * @param count the count of array elements to write along each dimension
     */
    @Override public void write(long[] memorypos, NamedMultiDimArray buffer, long[] bufferpos, long[] count)
    {
        bufferdirector buffer1 = new bufferdirector(buffer);
        try
        {
            innerclient.write(long_to_vector_uint64(memorypos), buffer1, long_to_vector_uint64(bufferpos),
                              long_to_vector_uint64(count));
        }
        finally
        {
            buffer1.finalize();
        }
    }
}
