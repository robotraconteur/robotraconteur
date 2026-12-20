package com.robotraconteur;

/**
 * Single dimensional numeric primitive random access memory region.
 *
 * <p>Memories represent random access memory regions that are typically represented as arrays of
 * various shapes and types. Memories can be declared in service definition files using the
 * {@code memory} member keyword within object declarations. Services expose memories to clients,
 * and the nodes will proxy read, write, and parameter requests between the client and service. The
 * node will also break up large requests to avoid the message size limit of the transport.</p>
 *
 * <p>The ArrayMemory class is used to represent a single dimensional numeric primitive array.
 * Multidimensional numeric primitive arrays should use {@link MultiDimArrayMemory}. Valid element
 * types are {@code double}, {@code float}, {@code byte}, {@code short}, {@code int}, {@code long},
 * the unsigned types ({@code UnsignedBytes}, {@code UnsignedShorts}, {@code UnsignedInts},
 * {@code UnsignedLongs}), {@code boolean}, {@code CDouble} and {@code CSingle}.</p>
 *
 * <p>ArrayMemory instances are attached to an array, either when constructed or later using
 * {@link #attach(Object)}.</p>
 *
 * <p>ArrayMemory instances returned by clients are special implementations designed to proxy
 * requests to the service. They cannot be attached to an arbitrary array.</p>
 *
 * @param <T> the Java array type of the memory, for example {@code double[]}, {@code CDouble[]} or
 *        {@code UnsignedBytes}
 */
public class ArrayMemory<T>
{

    /**
     * The array the memory is attached to.
     */
    protected T memory;

    /**
     * Construct a new ArrayMemory instance.
     *
     * <p>The new instance will not be attached to an array.</p>
     */
    public ArrayMemory()
    {}

    /**
     * Construct a new ArrayMemory instance attached to an array.
     *
     * @param memory the array to attach
     */
    public ArrayMemory(T memory)
    {
        this.memory = memory;
    }

    /**
     * Attach this memory instance to an array.
     *
     * @param memory the array to attach
     */
    public void attach(T memory)
    {
        this.memory = memory;
    }

    /**
     * Return the length of the array memory.
     *
     * <p>When used with a memory returned by a client, this function will call the service to
     * execute the request.</p>
     *
     * @return the number of elements in the memory
     */
    public long length()
    {
        return DataTypeUtil.getArrayLength(this.memory);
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
    public void read(long memorypos, T buffer, long bufferpos, long count)
    {

        DataTypeUtil.arraycopy((Object)memory, (int)memorypos, (Object)buffer, (int)bufferpos, (int)count);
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
    public void write(long memorypos, T buffer, long bufferpos, long count)
    {

        DataTypeUtil.arraycopy(buffer, (int)bufferpos, memory, (int)memorypos, (int)count);
    }
}
