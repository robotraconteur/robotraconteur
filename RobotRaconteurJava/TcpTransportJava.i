
%typemap("javacode") RobotRaconteur::TcpTransport
%{
/**
 * Enables node discovery listening.
 *
 * <p>The flags select the IP scopes to listen on. See {@link IPNodeDiscoveryFlags}.</p>
 *
 * @param flags the flags specifying the scope
 */
public final void enableNodeDiscoveryListening(IPNodeDiscoveryFlags flags)
{
	enableNodeDiscoveryListening(flags.swigValue());
}

/**
 * Enables node discovery announce.
 *
 * <p>The flags select the IP scopes to announce on. See {@link IPNodeDiscoveryFlags}.</p>
 *
 * @param flags the flags specifying the scope
 */
public final void enableNodeAnnounce(IPNodeDiscoveryFlags flags)
{
	enableNodeAnnounce(flags.swigValue());
}

/**
 * Checks if the connection used by a client object reference is using TLS.
 *
 * <p>Throws a {@code ConnectionException} if the connection is not valid or is not using
 * {@code TcpTransport}.</p>
 *
 * @param obj a client object reference returned by {@code RobotRaconteurNode.connectService()}
 *     or an {@code objref} member
 * @return {@code true} if the connection is using TLS, otherwise {@code false}
 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
 */
public final boolean isTransportConnectionSecure(Object obj)
{
	if (!(obj instanceof ServiceStub))
	{
		throw new UnsupportedOperationException("Object is not a Robot Raconteur reference");
	}
	ServiceStub s = (ServiceStub)obj;

	return _IsTransportConnectionSecure(s.rr_innerstub);
}

/**
 * Checks if the peer of a client connection is using TLS and has been verified using a
 * certificate.
 *
 * <p>Checks if the peer server node has a valid certificate. Throws a
 * {@code ConnectionException} if the connection is not valid or is not using
 * {@code TcpTransport}.</p>
 *
 * @param obj a client object reference returned by {@code RobotRaconteurNode.connectService()}
 *     or an {@code objref} member
 * @return {@code true} if the peer node has been verified with a certificate, otherwise
 *     {@code false}
 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
 */
public final boolean isSecurePeerIdentityVerified(Object obj)
{
	if (!(obj instanceof ServiceStub))
	{
		throw new UnsupportedOperationException("Object is not a Robot Raconteur reference");
	}
	ServiceStub s = (ServiceStub)obj;

	return _IsSecurePeerIdentityVerified(s.rr_innerstub);
}

/**
 * Returns the identity of the peer of a client connection secured using TLS.
 *
 * <p>Returns the NodeID of a peer verified using TLS certificates, as a string. Throws an
 * {@code AuthenticationException} if the peer has not been verified.</p>
 *
 * @param obj a client object reference returned by {@code RobotRaconteurNode.connectService()}
 *     or an {@code objref} member
 * @return the verified peer NodeID as a string
 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
 */
public final String getSecurePeerIdentity(Object obj)
{
	if (!(obj instanceof ServiceStub))
	{
		throw new UnsupportedOperationException("Object is not a Robot Raconteur reference");
	}
	ServiceStub s = (ServiceStub)obj;

	return _GetSecurePeerIdentity(s.rr_innerstub);
}

%}

%include "TcpTransport.i"
