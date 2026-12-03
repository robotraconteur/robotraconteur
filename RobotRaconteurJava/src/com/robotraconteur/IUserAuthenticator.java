package com.robotraconteur;

/**
 * Interface for custom user authenticators.
 *
 * <p>Implement this interface and pass the implementation to {@link ServiceSecurityPolicy} to use custom
 * authentication for a service.</p>
 */
public interface IUserAuthenticator
{
    /**
     * Authenticate a user using username and credentials.
     *
     * <p>The service will call {@code authenticateUser()} when clients attempt to authenticate. The username and
     * credentials are passed to {@code RobotRaconteurNode.connectService()} or
     * {@code RobotRaconteurNode.asyncConnectService()} by the client. The authenticator must analyze these values to
     * decide how to authenticate the user.</p>
     *
     * <p>On successful authentication, return a populated {@link AuthenticatedUser} object. On failure, throw an
     * exception.</p>
     *
     * @param username The username provided by the client
     * @param credentials The credentials provided by the client
     * @param context The context of the service requesting authentication
     * @return An authenticated user object
     */
    AuthenticatedUser authenticateUser(String username, java.util.Map<String, Object> credentials,
                                       ServerContext context);
}
