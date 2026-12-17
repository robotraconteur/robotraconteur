%typemap("cscode") RobotRaconteur::ManagedTransport
%{

private static RobotRaconteur.ServiceStub ManagedTransport_GetStub(object obj)
{
	if (obj==null) throw new NullReferenceException();
	RobotRaconteur.ServiceStub s=obj as RobotRaconteur.ServiceStub;
	if (s==null) throw new InvalidOperationException("Object is not a Robot Raconteur reference");
	return s;
}

public map_strstr GetConnectionAttributes(object obj)
{
	return _GetConnectionAttributes(ManagedTransport_GetStub(obj).rr_innerstub);
}

public bool IsSecurePeerIdentityVerified(object obj)
{
	return _IsSecurePeerIdentityVerified(ManagedTransport_GetStub(obj).rr_innerstub);
}

public string GetSecurePeerIdentity(object obj)
{
	return _GetSecurePeerIdentity(ManagedTransport_GetStub(obj).rr_innerstub);
}

%}

%include "ManagedTransport.i"
