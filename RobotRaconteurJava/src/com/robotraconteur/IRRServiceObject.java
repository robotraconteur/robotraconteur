package com.robotraconteur;

/**
 * Interface for service objects to receive service notifications.
 *
 * <p>Service objects are passed to the service, either when the service is registered or using {@code objref}
 * members. The service initializes the object by configuring events, pipes, callbacks, and wires for use. The object
 * may implement {@code IRRServiceObject} to receive notification of when this process is complete, and to receive the
 * {@link ServerContext} and the service path of the object. {@link #rRInitServiceObject(ServerContext, String)} is
 * called after the object has been initialized to provide this information.</p>
 */
public interface IRRServiceObject
{
    /**
     * Function called after the service object has been initialized.
     *
     * <p>Implement in the service object to receive notification that the service object has been initialized, the
     * {@link ServerContext}, and the service path.</p>
     *
     * @param context The {@code ServerContext} owning the object
     * @param service_path The object service path
     */
    void rRInitServiceObject(ServerContext context, String service_path);
}
