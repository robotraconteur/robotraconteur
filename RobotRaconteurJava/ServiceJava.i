%typemap(javaimports) RobotRaconteur::ServerContext
%{
import java.util.*;
%}

%typemap(javacode) RobotRaconteur::ServerContext
%{

//public delegate void ServerServiceListenerDelegate(ServerContext service, ServerServiceListenerEventType ev, object parameter);
/**
 * Sets the service attributes.
 *
 * <p>Attributes are made available to clients during service discovery. Attributes should be
 * concise and should not use any user defined types.</p>
 *
 * @param attributes the service attributes
 */
public void setServiceAttributes(Map<String,Object> attributes)
{
  MessageElement m = new MessageElement("value",RobotRaconteurNode.s().packVarType(attributes));
  _SetServiceAttributes(m);

}

/*
public void AddServerServiceListener(ServerServiceListenerDelegate listener)
{
  ServerServiceListenerDirectorJava d = new ServerServiceListenerDirectorJava(this, listener);
  d.objectheapid = RRObjectHeap.addObject(d);

  _AddServerServiceListener(d);
}*/

/**
 * Releases the specified service path and all sub-objects, notifying all clients.
 *
 * <p>Services take ownership of objects returned by {@code objref} members, and only request each
 * object once. Later requests return the cached object. If the object returned by an
 * {@code objref} has changed, the service must call this method so that the object is requested
 * again. This releases the object specified by the service path and all sub-objects.</p>
 *
 * <p>This overload notifies all clients that the {@code objref} has been released. If the service
 * path contains a session key, use {@link #releaseServicePath(String, long[])} so that only the
 * client owning the session is notified.</p>
 *
 * @param path the service path to release
 */
public void releaseServicePath(String path)
{
	_ReleaseServicePath(path);
}

/**
 * Releases the specified service path and all sub-objects, notifying the specified clients.
 *
 * <p>Services take ownership of objects returned by {@code objref} members, and only request each
 * object once. Later requests return the cached object. If the object returned by an
 * {@code objref} has changed, the service must call this method so that the object is requested
 * again. This releases the object specified by the service path and all sub-objects.</p>
 *
 * <p>This overload notifies only the specified clients that the {@code objref} has been released.
 * Use this overload if the service path contains a session key, so the session key is not
 * leaked.</p>
 *
 * @param path the service path to release
 * @param endpoints the client endpoint IDs to notify of the released service path
 */
public void releaseServicePath(String path, long[] endpoints)
{
	vectoruint32 o=new vectoruint32();
	for(int i=0; i<endpoints.length; i++)
	{
		o.add(endpoints[i]);
	}

	_ReleaseServicePath(path,o);
}

%}

%typemap("javaimports") RobotRaconteur::AuthenticatedUser
%{
import java.util.*;
%}

%typemap("javacode") RobotRaconteur::AuthenticatedUser
%{

/**
 * Returns the authenticated username.
 *
 * @return the username
 */
public String getUsername()
  {
	return _GetUsername();
  }

  /**
   * Returns the privileges of the user.
   *
   * @return the user privileges
   */
  public String[] getPrivileges()
  {
	  vectorstring in=_GetPrivileges();
	String[] o=new String[(int)in.size()];
	for (int i=0; i<o.length; i++)
	{
		o[i]=in.get(i);
	}
	return o;
  }

  /**
   * Returns the properties of the user.
   *
   * @return the user properties
   */
  public String[] getProperties()
  {
	  vectorstring in=_GetProperties();
	String[] o=new String[(int)in.size()];
	for (int i=0; i<o.length; i++)
	{
		o[i]=in.get(i);
	}
	return o;
  }

  /**
   * Returns the time the user logged in.
   *
   * @return the login time
   */
  public TimeSpec getLoginTime()
  {
	  return _GetLoginTime();

  }

  /**
   * Returns the time the user last accessed the service.
   *
   * @return the last access time
   */
  public TimeSpec getLastAccessTime()
  {
	  return _GetLastAccessTime();


  }

%}

%include "Service.i"
