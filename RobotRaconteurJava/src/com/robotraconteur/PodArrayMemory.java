package com.robotraconteur;

import java.lang.reflect.Array;

/**
 * Single dimensional pod random access memory region.
 *
 * <p>Memories represent random access memory regions that are typically represented as arrays of
 * various shapes and types. Memories can be declared in service definition files using the
 * {@code memory} member keyword within object declarations. Services expose memories to clients,
 * and the nodes will proxy read, write, and parameter requests between the client and service. The
 * node will also break up large requests to avoid the message size limit of the transport.</p>
 *
 * <p>The PodArrayMemory class is used to represent a single dimensional pod array. Multidimensional
 * pod arrays should use {@link PodMultiDimArrayMemory}. The pod type must be declared in a service
 * definition using the {@code pod} keyword, and generated using RobotRaconteurGen.</p>
 *
 * <p>PodArrayMemory instances are attached to an array, either when constructed or later using
 * {@link #attach(Object)}.</p>
 *
 * <p>PodArrayMemory instances returned by clients are special implementations designed to proxy
 * requests to the service. They cannot be attached to an arbitrary array.</p>
 *
 * @param <T> the Java array type of the pod, for example {@code MyPod[]}
 */
public class PodArrayMemory<T> extends ArrayMemory<T>
{

    /**
     * Construct a new PodArrayMemory instance.
     *
     * <p>The new instance will not be attached to an array.</p>
     */
    public PodArrayMemory()
    {
        super();
    }

    /**
     * Construct a new PodArrayMemory instance attached to an array.
     *
     * @param memory the array to attach
     */
    public PodArrayMemory(T memory)
    {
        super(memory);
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
        return Array.getLength(memory);
    }
}
