package com.robotraconteur;

/**
 * Marker interface implemented by all generated {@code pod} types.
 *
 * <p>{@code RobotRaconteurGen} generates a Java class for each {@code pod} in a service definition.
 * The class implements this interface and has a public field for each {@code field} member. Pods
 * are similar to structures, but always have the same size: they can contain only numeric types,
 * other pods and named arrays, with fixed or maximum length arrays and fixed shape multidimensional
 * arrays. Multidimensional array fields are stored as flattened arrays in column major order.</p>
 *
 * <p>Arrays of pods are stored as Java arrays of the generated class, and multidimensional arrays
 * of pods use {@link PodMultiDimArray}. A scalar pod in a {@code varvalue} is sent as a single
 * element array.</p>
 *
 * <p>This interface has no methods. Users do not implement it directly.</p>
 */
public interface RRPod
{}
