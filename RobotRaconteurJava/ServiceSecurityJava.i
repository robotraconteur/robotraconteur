
%typemap(javainterfaces) RobotRaconteur::UserAuthenticator "IUserAuthenticator";
%typemap(javacode) RobotRaconteur::UserAuthenticator
%{
	@Override
	/**
	 * Authenticates a user using a username and credentials.
	 *
	 * <p>The service calls this method when clients attempt to authenticate. The username and
	 * credentials are the values passed by the client to {@code RobotRaconteurNode.connectService()}
	 * or {@code RobotRaconteurNode.asyncConnectService()}.</p>
	 *
	 * <p>On successful authentication, returns a populated {@link AuthenticatedUser}. On failure,
	 * throws an exception.</p>
	 *
	 * @param username the username provided by the client
	 * @param credentials the credentials provided by the client
	 * @param context the context of the service requesting authentication
	 * @return the authenticated user
	 */
	public  AuthenticatedUser authenticateUser(String username, java.util.Map<String,Object> credentials, ServerContext context)
	{
		MessageElement c = MessageElementUtil.<String,Object>packMapType("credentials", credentials, String.class, Object.class);
		return _AuthenticateUser(username, c, context);
	}


%}



%typemap(javacode) RobotRaconteur::ServiceSecurityPolicy
%{

	static private class WrappedUserAuthenticatorDirectorNET extends WrappedUserAuthenticatorDirector
	{
		IUserAuthenticator target;

		public WrappedUserAuthenticatorDirectorNET(IUserAuthenticator target)
		{
			this.target = target;
		}


		@Override
		public AuthenticatedUser authenticateUser(String username, MessageElement credentials, ServerContext context)
		{
			IUserAuthenticator t = target;
			if (t == null) throw new AuthenticationException("Authenticator internal error");

			java.util.Map<String, Object> c2 = MessageElementUtil.<String, Object>unpackMapType(credentials);

			AuthenticatedUser ret = t.authenticateUser(username, c2, context);
			return ret;

		}

	}

  /**
   * Constructs a new security policy.
   *
   * <p>The authenticator may be a built-in authenticator such as
   * {@link PasswordFileUserAuthenticator}, or a user implementation of
   * {@link IUserAuthenticator}.</p>
   *
   * <p>Common policies are {@code "requirevaliduser"}, set to {@code "true"} or {@code "false"}, and
   * {@code "allowobjectlock"}, set to {@code "true"} or {@code "false"}.</p>
   *
   * @param authenticator the user authenticator
   * @param Policies the security policies
   */
  public ServiceSecurityPolicy(IUserAuthenticator authenticator, java.util.Map<String,String> Policies) {
	 map_strstr Policies2=new map_strstr();
	 for (java.util.Map.Entry<String,String> m : Policies.entrySet())
	 {
		 Policies2.put(m.getKey(), m.getValue());
	 }

	 NativeUserAuthenticator a2;
	 if (authenticator instanceof NativeUserAuthenticator)
	{
		a2= (NativeUserAuthenticator)authenticator;
	}
	else
	{

		WrappedUserAuthenticatorDirectorNET n = new WrappedUserAuthenticatorDirectorNET(authenticator);
		int id = RRObjectHeap.addObject(n);
		WrappedUserAuthenticator a3 = new WrappedUserAuthenticator();
		a3.setRRDirector(n, id);
		a2=a3;

	}

	 swigCPtr=RobotRaconteurJavaJNI.new_ServiceSecurityPolicy(NativeUserAuthenticator.getCPtr(a2), a2, map_strstr.getCPtr(Policies2), Policies2);

  }
%}

%include "ServiceSecurity.i"
