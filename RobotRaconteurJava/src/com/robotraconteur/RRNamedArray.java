package com.robotraconteur;

/**
 * Marker interface implemented by all generated {@code namedarray} types.
 *
 * <p>{@code RobotRaconteurGen} generates a Java class for each {@code namedarray} in a service
 * definition. The class implements this interface and has a public field for each {@code field}
 * member. A named array is data that can be read either as a structure or as a numeric array; for
 * example, a three element vector can be read as fields {@code (x, y, z)} or as a three element
 * array. All fields use the same numeric type, and fields can be numeric scalars, fixed length
 * numeric arrays, or other named arrays with the same numeric type.</p>
 *
 * <p>Arrays of named arrays are stored as Java arrays of the generated class, and multidimensional
 * arrays of named arrays use {@link NamedMultiDimArray}. On the wire, named arrays are sent as
 * flattened numeric arrays. A scalar named array in a {@code varvalue} is sent as a single element
 * array.</p>
 *
 * <p>This interface has no methods. Users do not implement it directly.</p>
 */
public interface RRNamedArray
{}
