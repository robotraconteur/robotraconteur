package com.robotraconteur;

/**
 * Numeric primitive multidimensional array value type.
 *
 * <p>Stores a Robot Raconteur numeric multidimensional array, declared in service definitions as,
 * for example, {@code double[*]} or {@code uint8[2,3]}.</p>
 *
 * <p>A multidimensional array is stored as an {@code int[]} array of dimensions and a one
 * dimensional array of the elements in column major ("Fortran") order, where the first index
 * changes fastest. For example, element {@code (i, j)} of a matrix with dimensions {@code {m, n}}
 * is at index {@code i + j*m} of the flattened array. The number of elements must equal the product
 * of the dimensions.</p>
 *
 * <p>The flattened array stored in {@link #array} must be one of these Java types, depending on the
 * Robot Raconteur element type:</p>
 *
 * <ul>
 * <li>{@code double}: {@code double[]}</li>
 * <li>{@code single}: {@code float[]}</li>
 * <li>{@code int8}: {@code byte[]}</li>
 * <li>{@code uint8}: {@link UnsignedBytes}</li>
 * <li>{@code int16}: {@code short[]}</li>
 * <li>{@code uint16}: {@link UnsignedShorts}</li>
 * <li>{@code int32}: {@code int[]}</li>
 * <li>{@code uint32}: {@link UnsignedInts}</li>
 * <li>{@code int64}: {@code long[]}</li>
 * <li>{@code uint64}: {@link UnsignedLongs}</li>
 * <li>{@code cdouble}: {@code CDouble[]}</li>
 * <li>{@code csingle}: {@code CSingle[]}</li>
 * <li>{@code bool}: {@code boolean[]}</li>
 * </ul>
 *
 * <p>Example of a 2 by 3 {@code double} matrix: {@code new MultiDimArray(new int[] {2, 3}, new
 * double[6])}.</p>
 */
public class MultiDimArray
{

    /**
     * Constructs an empty multidimensional array.
     *
     * <p>{@link #dims} and {@link #array} are left {@code null} and must be set before use.</p>
     */
    public MultiDimArray()
    {}

    /**
     * Constructs a multidimensional array from dimensions and flattened data.
     *
     * <p>The arrays are stored by reference, not copied.</p>
     *
     * @param dims the dimensions of the array
     * @param array the flattened array data in column major ("Fortran") order. See the class
     *     description for the allowed types.
     */
    public MultiDimArray(int[] dims, Object array)
    {
        this.dims = dims;
        this.array = array;
    }

    /**
     * The dimensions of the array.
     */
    public int[] dims;
    /**
     * The data of the array, flattened in column major ("Fortran") order.
     *
     * <p>See the class description for the Java array types allowed for each element type.</p>
     */
    public Object array;

    /**
     * Retrieves a block of this array and copies it into another array.
     *
     * <p>Copies the block that starts at {@code memorypos} and spans {@code count} elements in each
     * dimension from this array into {@code buffer}, starting at {@code bufferpos}. Both arrays are
     * indexed in column major order. All position and count arrays must have one entry for each
     * dimension, and the block must lie inside both arrays.</p>
     *
     * @param memorypos the position in this array to start reading from, one index per dimension
     * @param buffer the array that receives the data. It must use the same element type as this
     *     array.
     * @param bufferpos the position in {@code buffer} to start writing to, one index per dimension
     * @param count the number of elements to copy in each dimension
     */
    public void retrieveSubArray(int[] memorypos, MultiDimArray buffer, int[] bufferpos, int[] count)
    {
        // cSpell: ignore mema, memb

        MultiDimArray mema = this;
        MultiDimArray memb = buffer;

        vectoruint32 mema_dims1 = new vectoruint32();
        for (int i = 0; i < mema.dims.length; i++)
            mema_dims1.add((long)mema.dims[i]);
        vectoruint32 memorypos1 = new vectoruint32();
        for (int i = 0; i < memorypos.length; i++)
            memorypos1.add((long)memorypos[i]);
        vectoruint32 memb_dims1 = new vectoruint32();
        for (int i = 0; i < memb.dims.length; i++)
            memb_dims1.add((long)memb.dims[i]);
        vectoruint32 bufferpos1 = new vectoruint32();
        for (int i = 0; i < bufferpos.length; i++)
            bufferpos1.add((long)bufferpos[i]);
        vectoruint32 count1 = new vectoruint32();
        for (int i = 0; i < count.length; i++)
            count1.add((long)count[i]);

        MultiDimArray_CalculateCopyIndicesIter iter = RobotRaconteurJava.multiDimArray_CalculateCopyIndicesBeginIter(
            mema_dims1, memorypos1, memb_dims1, bufferpos1, count1);

        long[] len = new long[1];
        long[] indexa = new long[1];
        long[] indexb = new long[1];

        while (iter.next(indexa, indexb, len))
        {
            DataTypeUtil.arraycopy(mema.array, (int)indexa[0], memb.array, (int)indexb[0], (int)len[0]);
        }
    }

    /**
     * Assigns a block of this array from another array.
     *
     * <p>Copies the block that starts at {@code bufferpos} and spans {@code count} elements in each
     * dimension from {@code buffer} into this array, starting at {@code memorypos}. Both arrays are
     * indexed in column major order. All position and count arrays must have one entry for each
     * dimension, and the block must lie inside both arrays.</p>
     *
     * @param memorypos the position in this array to start writing to, one index per dimension
     * @param buffer the array to copy the data from. It must use the same element type as this
     *     array.
     * @param bufferpos the position in {@code buffer} to start reading from, one index per
     *     dimension
     * @param count the number of elements to copy in each dimension
     */
    public void assignSubArray(int[] memorypos, MultiDimArray buffer, int[] bufferpos, int[] count)
    {

        MultiDimArray mema = this;
        MultiDimArray memb = buffer;

        vectoruint32 mema_dims1 = new vectoruint32();
        for (int i = 0; i < mema.dims.length; i++)
            mema_dims1.add((long)mema.dims[i]);
        vectoruint32 memorypos1 = new vectoruint32();
        for (int i = 0; i < memorypos.length; i++)
            memorypos1.add((long)memorypos[i]);
        vectoruint32 memb_dims1 = new vectoruint32();
        for (int i = 0; i < memb.dims.length; i++)
            memb_dims1.add((long)memb.dims[i]);
        vectoruint32 bufferpos1 = new vectoruint32();
        for (int i = 0; i < bufferpos.length; i++)
            bufferpos1.add((long)bufferpos[i]);
        vectoruint32 count1 = new vectoruint32();
        for (int i = 0; i < count.length; i++)
            count1.add((long)count[i]);

        MultiDimArray_CalculateCopyIndicesIter iter = RobotRaconteurJava.multiDimArray_CalculateCopyIndicesBeginIter(
            mema_dims1, memorypos1, memb_dims1, bufferpos1, count1);

        long[] len = new long[1];
        long[] indexa = new long[1];
        long[] indexb = new long[1];

        while (iter.next(indexa, indexb, len))
        {
            DataTypeUtil.arraycopy(memb.array, (int)indexb[0], mema.array, (int)indexa[0], (int)len[0]);
        }
    }
}
