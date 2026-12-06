%rename(_GetConnectionAttributes) GetConnectionAttributes;
%rename(_IsSecurePeerIdentityVerified) IsSecurePeerIdentityVerified;
%rename(_GetSecurePeerIdentity) GetSecurePeerIdentity;
%rename(_CreateFromEnvironment) CreateFromEnvironment;

%pythonnondynamic RobotRaconteur::ManagedTransport;

%include "ManagedTransport.i"

#ifndef ROBOTRACONTEUR_NO_MANAGED_TRANSPORT
%extend RobotRaconteur::ManagedTransport
{
%pythoncode
%{
	def GetConnectionAttributes(self,obj):
		"""
		Get the attributes the broker attested for a connection

		Contains at least ``mode``, ``scheme``, ``verified``, and when supplied by the
		broker ``peer_nodeid``, ``peer_nodename``, ``peer_username``, plus broker
		attributes prefixed with ``attr.``

		:param obj: The client object reference or endpoint id
		:rtype: Dict[str,str]
		"""
		if (hasattr(obj,'rrinnerstub')):
			obj=obj.rrinnerstub
		return dict(self._GetConnectionAttributes(obj))

	def IsSecurePeerIdentityVerified(self,obj):
		"""
		Check if the broker attested the peer identity of a connection

		:param obj: The client object reference or endpoint id
		:rtype: bool
		"""
		if (hasattr(obj,'rrinnerstub')):
			obj=obj.rrinnerstub
		return self._IsSecurePeerIdentityVerified(obj)

	def GetSecurePeerIdentity(self,obj):
		"""
		Get the broker attested peer NodeID of a connection as a string

		Throws AuthenticationException if the peer is not verified

		:param obj: The client object reference or endpoint id
		:rtype: str
		"""
		if (hasattr(obj,'rrinnerstub')):
			obj=obj.rrinnerstub
		return self._GetSecurePeerIdentity(obj)

	@staticmethod
	def CreateFromEnvironment(node):
		"""
		Create, register and start transports from ROBOTRACONTEUR_MANAGED_BROKERS

		Returns an empty list if the variable is not set

		:param node: The node to use
		:rtype: List[ManagedTransport]
		"""
		return list(ManagedTransport._CreateFromEnvironment(node))
%}
}
#endif
