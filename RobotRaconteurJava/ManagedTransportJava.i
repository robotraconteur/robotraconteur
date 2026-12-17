%typemap("javacode") RobotRaconteur::ManagedTransport
%{
private static ServiceStub managedTransportGetStub(Object obj)
{
	if (!(obj instanceof ServiceStub))
	{
		throw new UnsupportedOperationException("Object is not a Robot Raconteur reference");
	}
	return (ServiceStub)obj;
}

/**
 * Returns the attributes the broker attested for the connection used by a client object reference.
 *
 * @param obj the client object reference
 * @return the connection attributes
 */
public final map_strstr getConnectionAttributes(Object obj)
{
	return _GetConnectionAttributes(managedTransportGetStub(obj).rr_innerstub);
}

/**
 * Checks if the broker attested the peer identity of the connection used by a client object reference.
 *
 * @param obj the client object reference
 * @return {@code true} if the peer identity is verified
 */
public final boolean isSecurePeerIdentityVerified(Object obj)
{
	return _IsSecurePeerIdentityVerified(managedTransportGetStub(obj).rr_innerstub);
}

/**
 * Returns the broker attested peer NodeID of the connection used by a client object reference.
 *
 * @param obj the client object reference
 * @return the peer NodeID as a string
 */
public final String getSecurePeerIdentity(Object obj)
{
	return _GetSecurePeerIdentity(managedTransportGetStub(obj).rr_innerstub);
}
%}

%include "ManagedTransport.i"
