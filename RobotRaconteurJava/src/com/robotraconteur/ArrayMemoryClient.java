package com.robotraconteur;
import java.lang.*;
import java.math.*;

/**
 * Client side implementation of {@link ArrayMemory}.
 *
 * <p>This is the client-side implementation returned by the generated stub for a {@code memory}
 * member. Requests are proxied to the service, and large requests are broken up to avoid the
 * message size limit of the transport. It cannot be attached to a local array.</p>
 *
 * @param <T> the Java array type of the memory
 */
public class ArrayMemoryClient<T> extends ArrayMemory<T>
{
    private ArrayMemoryBase innerarray;

    /**
     * Internal use only; called by generated code.
     *
     * @param innerarray the wrapped native memory client
     */
    public ArrayMemoryClient(ArrayMemoryBase innerarray)
    {
        this.innerarray = innerarray;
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
        return innerarray.length().longValue();
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public override void Read(ulong memorypos, T[] buffer, ulong bufferpos, ulong count)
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
        RRBaseArray dat = null;
        try
        {
            dat =
                WrappedArrayMemoryClientUtil.read(innerarray, BigInteger.valueOf(memorypos), BigInteger.valueOf(count));
            T dat2 = (T)MessageElementDataUtil.rRBaseArrayToArray(dat);
            DataTypeUtil.arraycopy(dat2, 0, buffer, (int)bufferpos, (int)count);
        }
        finally
        {
            if (dat != null)
                dat.delete();
        }
    }

    // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
    // ORIGINAL LINE: public override void Write(ulong memorypos, T[] buffer, ulong bufferpos, ulong count)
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
        T buffer3;
        // C# TO JAVA CONVERTER WARNING: Unsigned integer types have no direct equivalent in Java:
        // ORIGINAL LINE: if ((ulong)buffer.Length == count)
        if ((long)DataTypeUtil.getArrayLength(buffer) == count)
        {
            buffer3 = buffer;
        }
        else
        {

            buffer3 = (T)DataTypeUtil.arrayFromDataType(innerarray.elementTypeID(), (int)count);
            DataTypeUtil.arraycopy(buffer, (int)bufferpos, buffer3, 0, (int)count);
        }

        RRBaseArray buffer2 = null;
        try
        {
            buffer2 = MessageElementDataUtil.arrayToRRBaseArray(buffer3);
            WrappedArrayMemoryClientUtil.write(innerarray, BigInteger.valueOf(memorypos), buffer2,
                                               BigInteger.valueOf(0), BigInteger.valueOf(count));
        }
        finally
        {
            if (buffer2 != null)
                buffer2.delete();
        }
    }
}
