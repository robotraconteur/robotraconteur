package com.robotraconteur;

/**
 * Multidimensional pod random access memory region.
 *
 * <p>Memories represent random access memory regions that are typically represented as arrays of
 * various shapes and types. Memories can be declared in service definition files using the
 * {@code memory} member keyword within object declarations. Services expose memories to clients,
 * and the nodes will proxy read, write, and parameter requests between the client and service. The
 * node will also break up large requests to avoid the message size limit of the transport.</p>
 *
 * <p>The PodMultiDimArrayMemory class is used to represent a multidimensional pod array. Single
 * dimensional pod arrays should use {@link PodArrayMemory}. The pod type must be declared in a
 * service definition using the {@code pod} keyword, and generated using RobotRaconteurGen.</p>
 *
 * <p>PodMultiDimArrayMemory instances are attached to a {@link PodMultiDimArray}, either when
 * constructed or later using {@link #attach(PodMultiDimArray)}.</p>
 *
 * <p>PodMultiDimArrayMemory instances returned by clients are special implementations designed to
 * proxy requests to the service. They cannot be attached to an arbitrary array.</p>
 *
 * @param <T> the Java array type of the pod, for example {@code MyPod[]}
 */
public class PodMultiDimArrayMemory<T>
{

    private PodMultiDimArray multimemory;

    /**
     * Construct a new PodMultiDimArrayMemory instance.
     *
     * <p>The new instance will not be attached to an array.</p>
     */
    public PodMultiDimArrayMemory()
    {}

    /**
     * Construct a new PodMultiDimArrayMemory instance attached to a {@link PodMultiDimArray}.
     *
     * @param memory the array to attach
     */
    public PodMultiDimArrayMemory(PodMultiDimArray memory)
    {

        multimemory = memory;
    }

    /**
     * Attach this memory instance to a {@link PodMultiDimArray}.
     *
     * @param memory the array to attach
     */
    public void attach(PodMultiDimArray memory)
    {

        this.multimemory = memory;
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
    public long[] dimensions()
    {
        int[] dims1 = multimemory.dims;
        long[] dims2 = new long[dims1.length];
        System.arraycopy(dims1, 0, dims2, 0, dims1.length);
        return dims2;
    }

    /**
     * The number of dimensions in the memory array.
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @return the number of dimensions
     */
    public long dimCount()
    {
        return (long)multimemory.dims.length;
    }

    private int[] long_to_int(long[] v)
    {
        int[] o = new int[v.length];
        for (int i = 0; i < v.length; i++)
        {
            o[i] = (int)v[i];
        }
        return o;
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
    public void read(long[] memorypos, PodMultiDimArray buffer, long[] bufferpos, long[] count)
    {
        multimemory.retrieveSubArray(long_to_int(memorypos), buffer, long_to_int(bufferpos), long_to_int(count));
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
    public void write(long[] memorypos, PodMultiDimArray buffer, long[] bufferpos, long[] count)
    {
        multimemory.assignSubArray(long_to_int(memorypos), buffer, long_to_int(bufferpos), long_to_int(count));
    }
}
