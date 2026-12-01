package com.robotraconteur;

/**
 * Multidimensional numeric primitive random access memory region.
 *
 * <p>Memories represent random access memory regions that are typically represented as arrays of
 * various shapes and types. Memories can be declared in service definition files using the
 * {@code memory} member keyword within object declarations. Services expose memories to clients,
 * and the nodes will proxy read, write, and parameter requests between the client and service. The
 * node will also break up large requests to avoid the message size limit of the transport.</p>
 *
 * <p>The MultiDimArrayMemory class is used to represent a multidimensional numeric primitive array.
 * Single dimensional numeric primitive arrays should use {@link ArrayMemory}.</p>
 *
 * <p>MultiDimArrayMemory instances are attached to a {@link MultiDimArray}, either when constructed
 * or later using {@link #attach(MultiDimArray)}.</p>
 *
 * <p>MultiDimArrayMemory instances returned by clients are special implementations designed to
 * proxy requests to the service. They cannot be attached to an arbitrary array.</p>
 *
 * @param <T> the Java array type of the memory, for example {@code double[]}, {@code CDouble[]} or
 *        {@code UnsignedBytes}
 */
public class MultiDimArrayMemory<T>
{

    private MultiDimArray multimemory;

    /**
     * Construct a new MultiDimArrayMemory instance.
     *
     * <p>The new instance will not be attached to an array.</p>
     */
    public MultiDimArrayMemory()
    {}

    /**
     * Construct a new MultiDimArrayMemory instance attached to a {@link MultiDimArray}.
     *
     * @param memory the array to attach
     */
    public MultiDimArrayMemory(MultiDimArray memory)
    {

        multimemory = memory;
    }

    /**
     * Attach this memory instance to a {@link MultiDimArray}.
     *
     * @param memory the array to attach
     */
    public void attach(MultiDimArray memory)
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
        // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
        // ORIGINAL LINE: return multimemory.Dims.Select(x => (ulong)x).ToArray();
        int dimcount = multimemory.dims.length;
        long[] o = new long[dimcount];
        for (int i = 0; i < o.length; i++)
        {
            o[i] = multimemory.dims[i];
        }

        return o;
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
        // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
        // ORIGINAL LINE: return (ulong)multimemory.DimCount;
        return (long)multimemory.dims.length;
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public virtual void Read(ulong[] memorypos, MultiDimArray buffer, ulong[] bufferpos, ulong[]
    // count)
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
    public void read(long[] memorypos, MultiDimArray buffer, long[] bufferpos, long[] count)
    {
        int dimcount = multimemory.dims.length;
        int[] memorypos2 = new int[dimcount];
        int[] bufferpos2 = new int[dimcount];
        int[] count2 = new int[dimcount];

        for (int i = 0; i < dimcount; i++)
        {
            memorypos2[i] = (int)memorypos[i];
            bufferpos2[i] = (int)bufferpos[i];
            count2[i] = (int)count[i];
        }

        multimemory.retrieveSubArray(memorypos2, buffer, bufferpos2, count2);
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public virtual void Write(ulong[] memorypos, MultiDimArray buffer, ulong[] bufferpos, ulong[]
    // count)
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
    public void write(long[] memorypos, MultiDimArray buffer, long[] bufferpos, long[] count)
    {

        int dimcount = multimemory.dims.length;
        int[] memorypos2 = new int[dimcount];
        int[] bufferpos2 = new int[dimcount];
        int[] count2 = new int[dimcount];

        for (int i = 0; i < dimcount; i++)
        {
            memorypos2[i] = (int)memorypos[i];
            bufferpos2[i] = (int)bufferpos[i];
            count2[i] = (int)count[i];
        }

        multimemory.assignSubArray(memorypos2, buffer, bufferpos2, count2);
    }
}
