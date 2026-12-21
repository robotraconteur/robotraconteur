%rr_intrusive_ptr(RobotRaconteur::MessageElement)

%shared_ptr(RobotRaconteur::RobotRaconteurNode);

%rename("%(firstlowercase)s", %$isfunction) "";

%typemap("javaimports") RobotRaconteur::RobotRaconteurNode
%{
import java.util.*;
%}

%typemap("javacode") RobotRaconteur::RobotRaconteurNode
%{












//Typemap start

	private static RobotRaconteurNode csharp_s=null;

	/**
	 * Returns the singleton node.
	 *
	 * <p>The {@code RobotRaconteurNode} singleton can be used when only one instance of Robot Raconteur
	 * is required in a program, which is the normal case. The singleton must be shut down when the
	 * program exits, either manually using {@link #shutdown()} or automatically by using
	 * {@link ClientNodeSetup} or {@link ServerNodeSetup}.</p>
	 *
	 * @return the singleton node instance
	 */
	public static RobotRaconteurNode s()
	{
		if (csharp_s == null)
		{
			csharp_s = _get_s();

		}

		return csharp_s;
	}

	/**
	 * Returns the NodeID of this node.
	 *
	 * <p>If a NodeID has not been set, one is generated automatically.</p>
	 *
	 * @return the current NodeID
	 */
	public final NodeID getNodeID()
	{
		return _NodeID();
	}
	/**
	 * Sets the NodeID of this node.
	 *
	 * <p>The NodeID cannot be changed once it has been assigned.</p>
	 *
	 * @param value the new NodeID
	 */
	public final void setNodeID(NodeID value)
	{
		_SetNodeID(value);
	}

	/**
	 * Returns the NodeName of this node.
	 *
	 * <p>If a NodeName has not been set, this is an empty string.</p>
	 *
	 * @return the current NodeName
	 */
	public final String getNodeName()
	{
		return _NodeName();
	}
	/**
	 * Sets the NodeName of this node.
	 *
	 * <p>The NodeName cannot be changed once it has been assigned.</p>
	 *
	 * @param value the new NodeName
	 */
	public final void setNodeName(String value)
	{
		_SetNodeName(value);
	}

	private java.util.HashMap<String, ServiceFactory> servicetypes = new java.util.HashMap<String,ServiceFactory>();

	/**
	 * Registers a service type with the node.
	 *
	 * <p>Service types are generated from robdef service definitions by {@code RobotRaconteurGen}.
	 * Each generated service definition package contains a {@code ServiceFactory} subclass. A service
	 * type must be registered before clients can connect to services using it, or before a service
	 * using it can be registered.</p>
	 *
	 * @param servicetype the service factory implementing the type to register
	 */
	public final void registerServiceType(ServiceFactory servicetype)
	{
		synchronized (servicetypes)
		{
			servicetypes.put(servicetype.getServiceName(), servicetype);
			_RegisterServiceType(servicetype.serviceDef());
		}
	}

	/**
	 * Returns a previously registered service type.
	 *
	 * @param servicename the name of the service type to retrieve, for example
	 *     {@code com.robotraconteur.robotics.robot}
	 * @return the service factory
	 * @throws RuntimeException a {@code ServiceException} if the service type has not been registered
	 */
	public final ServiceFactory getServiceType(String servicename)
	{
		synchronized (servicetypes)
		{
			/*try
			{
				if (!servicetypes.containsKey(servicename))
				{
					String factoryname=servicename + "." + servicename.replace(".","__") + "Factory";
					Class factoryclass=Class.forName(factoryname);
					java.lang.reflect.Constructor constructor=factoryclass.getConstructor(new Class[] {});
					ServiceFactory factory=(ServiceFactory)constructor.newInstance();
					if (factory.getServiceName()==servicename)
					{
						servicetypes.put(servicename,factory);
					}

				}

			}
			catch (Exception e)
			{

			}	*/

			try
			{
				ServiceFactory f= servicetypes.get(servicename);
				if (f==null) throw new ServiceException("Could not find service type " + servicename);
				return f;
			}
			catch (Exception e)
			{
				throw new ServiceException("Could not find service type " + servicename);
			}
		}
	}

	/**
	 * Returns a previously registered service factory.
	 *
	 * <p>Same as {@link #getServiceType(String)}.</p>
	 *
	 * @param servicename the name of the service type to retrieve
	 * @return the service factory
	 * @throws RuntimeException a {@code ServiceException} if the service type has not been registered
	 */
	public final ServiceFactory getServiceFactory(String servicename)
	{
		return getServiceType(servicename);
	}







	/**
	 * Creates a client connection to a remote service using a URL.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the URL of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String url, String username, java.util.HashMap<String, Object> credentials)
	{
		return connectService(url, username, credentials, null, null);
	}

	/**
	 * Creates a client connection to a remote service using a URL.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the URL of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String url, String username)
	{
		return connectService(url, username, null, null, null);
	}

	/**
	 * Creates a client connection to a remote service using a URL.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the URL of the service to connect
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String url)
	{
		return connectService(url, null, null, null, null);
	}

	/**
	 * Creates a client connection to a remote service using a URL.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the URL of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param listener optional listener called on client events, or {@code null}. It receives the
	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
	 * @return the root object reference of the connected service
	 */
	public final Object connectService(String url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener)
	{
		return connectService(url, username, credentials, listener, null);
	}

	/**
	 * Creates a client connection to a remote service using a URL.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the URL of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param listener optional listener called on client events, or {@code null}. It receives the
	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
	 *     recommended.
	 * @return the root object reference of the connected service
	 */
	public final Object connectService(String url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype)
	{
		MessageElementData credentials2 = null;
		try
		{
		if (username == null)
		{
			username = "";
		}
		if (credentials != null)
		{
			credentials2 = (MessageElementData)packVarType(credentials);
		}

		ClientServiceListenerDirectorJava listener2 = null;
		if (listener != null)
		{


			listener2 = new ClientServiceListenerDirectorJava(listener);
			listener2.setObjectheapid(RRObjectHeap.addObject(listener2));
		}

		if (objecttype==null) objecttype="";

		WrappedServiceStub s = _ConnectService(url, username, credentials2, listener2, objecttype);
		ServiceStub s2 = getServiceType(s.getRR_objecttype().getServiceDefinition().getName()).createStub(s);
		if (listener2 != null)
		{
			listener2.stub = s2;



		}
		return s2;
		}
		finally
		{
			if (credentials2!=null) credentials2.delete();
		}

	}


	/**
	 * Creates a client connection to a remote service using one or more candidate URLs.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the candidate URLs of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String[] url, String username, java.util.HashMap<String, Object> credentials)
	{
		return connectService(url, username, credentials, null, null);
	}

	/**
	 * Creates a client connection to a remote service using one or more candidate URLs.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the candidate URLs of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String[] url, String username)
	{
		return connectService(url, username, null, null, null);
	}

	/**
	 * Creates a client connection to a remote service using one or more candidate URLs.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the candidate URLs of the service to connect
	 * @return the root object reference of the connected service
	 */
	public Object connectService(String[] url)
	{
		return connectService(url, null, null, null, null);
	}

	/**
	 * Creates a client connection to a remote service using one or more candidate URLs.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the candidate URLs of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param listener optional listener called on client events, or {@code null}. It receives the
	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
	 * @return the root object reference of the connected service
	 */
	public final Object connectService(String[] url, String username, java.util.HashMap<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener)
	{
		return connectService(url, username, credentials, listener, null);
	}

	/**
	 * Creates a client connection to a remote service using one or more candidate URLs.
	 *
	 * <p>Synchronously creates a connection to a remote service. URLs are either provided by the
	 * service, or are determined using discovery functions such as
	 * {@link #findServiceByType(String, String[])}. This is the primary way to create client
	 * connections.</p>
	 *
	 * <p>The username and credentials can be used to specify authentication information.</p>
	 *
	 * <p>The node attempts to instantiate a client object reference (proxy) based on the type
	 * information provided by the service. The type information contains the type of the object and
	 * all of its implemented types. The client normally wants one specific implemented type; specify
	 * this desired type in {@code objecttype} to avoid future compatibility issues. The returned object
	 * must be cast to the desired object type.</p>
	 *
	 * <p>The service type must have been registered with {@link #registerServiceType(ServiceFactory)}
	 * before connecting.</p>
	 *
	 * @param url the candidate URLs of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param listener optional listener called on client events, or {@code null}. It receives the
	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
	 *     recommended.
	 * @return the root object reference of the connected service
	 */
	public final Object connectService(String[] url, String username, java.util.HashMap<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype)
	{
		MessageElementData credentials2 = null;
		try
		{
		if (username == null)
		{
			username = "";
		}
		if (credentials != null)
		{
			credentials2 = (MessageElementData)packVarType(credentials);
		}

		ClientServiceListenerDirectorJava listener2 = null;
		if (listener != null)
		{

			listener2 = new ClientServiceListenerDirectorJava(listener);
			listener2.setObjectheapid(RRObjectHeap.addObject(listener2));
		}

		vectorstring url2 = new vectorstring();
		for (String ss : url)
		{
			url2.add(ss);
		}

		if (objecttype==null) objecttype="";

		WrappedServiceStub s = _ConnectService(url2, username, credentials2, listener2, objecttype);
		ServiceStub s2 = getServiceType(s.getRR_objecttype().getServiceDefinition().getName()).createStub(s);
		if (listener2 != null)
		{
			listener2.stub = s2;



		}
		return s2;
		}
		finally
		{
			if (credentials2!=null) credentials2.delete();
		}

	}

	/**
	 * Disconnects a client connection to a service.
	 *
	 * <p>Synchronously disconnects a client connection. Client connections are closed automatically
	 * by {@link #shutdown()}, so calling this method is optional.</p>
	 *
	 * @param obj the root object of the service to disconnect, as returned by {@code connectService()}
	 */
	public final void disconnectService(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		_DisconnectService(stub.rr_innerstub);
	}

	/**
	 * Returns the service attributes of a client connection.
	 *
	 * <p>Returns the service attributes of a client connected using {@code connectService()}.</p>
	 *
	 * @param obj the root object of the client connection
	 * @return map of the service attributes
	 */
	public final java.util.HashMap<String, Object> getServiceAttributes(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		MessageElement me=null;
		try
		{
		me=_GetServiceAttributes(stub.rr_innerstub);
		return (java.util.HashMap<String,Object>)unpackVarType(me);
		}
		finally
		{
		if (me!=null) me.delete();
		}
	}

	/**
	 * Returns the NodeID of the remote node from a client connection.
	 *
	 * @param obj the root object of the client connection
	 * @return the NodeID of the remote node
	 */
	public final NodeID getServiceNodeID(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		return _GetServiceNodeID(stub.rr_innerstub);
	}

	/**
	 * Returns the NodeName of the remote node from a client connection.
	 *
	 * @param obj the root object of the client connection
	 * @return the NodeName of the remote node
	 */
	public final String getServiceNodeName(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		return _GetServiceNodeName(stub.rr_innerstub);
	}

	/**
	 * Returns the name of the remote service from a client connection.
	 *
	 * @param obj the root object of the client connection
	 * @return the service name
	 */
	public final String getServiceName(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		return _GetServiceName(stub.rr_innerstub);
	}

	/**
	 * Returns the service path of a client object.
	 *
	 * @param obj the client object reference
	 * @return the service path of the object
	 */
	public final String getObjectServicePath(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		return _GetObjectServicePath(stub.rr_innerstub);
	}

	/**
	 * Returns the Robot Raconteur type of a connected service object.
	 *
	 * <p>{@code obj} must be returned by {@code connectService()}, {@code asyncConnectService()} or an
	 * {@code objref} member.</p>
	 *
	 * @param obj the object to query
	 * @return the fully qualified Robot Raconteur type of the object
	 */
	public final String getObjectType(Object obj)
	{
		ServiceStub stub = (ServiceStub)obj;
		return _GetObjectType(stub.rr_innerstub);
	}

	/**
	 * Packs a structure, pod, namedarray or their arrays and multidimensional arrays for transmission.
	 *
	 * <p>Looks up the registered {@link ServiceFactory} for the type of {@code s} and uses it to
	 * serialize the value. This method is normally called by generated code and is rarely needed in
	 * user code.</p>
	 *
	 * @param s the value to pack, or {@code null}
	 * @return the packed data, or {@code null} if {@code s} is {@code null}
	 */
	public final MessageElementData packStructure(Object s)
	{
		if (s == null)
		{
			return null;
		}

		Class c;

		if (s instanceof PodMultiDimArray)
		{
			PodMultiDimArray s2=(PodMultiDimArray)s;
			c=s2.pod_array.getClass();
		}
		else if (s instanceof NamedMultiDimArray)
		{
			NamedMultiDimArray s2=(NamedMultiDimArray)s;
			c=s2.namedarray_array.getClass();
		}
		else
		{
			c=s.getClass();
		}
		if (c.isArray())
		{
			c=c.getComponentType();
		}

		String servicename = RobotRaconteurNode.splitQualifiedName(getTypeString(c))[0];

		ServiceFactory f = getServiceType(servicename);


		return f.packStructure(s);
	}

	/**
	 * Unpacks a structure, pod, namedarray or their arrays and multidimensional arrays.
	 *
	 * <p>Looks up the registered {@link ServiceFactory} for the type of {@code l} and uses it to
	 * deserialize the value. This method is normally called by generated code and is rarely needed in
	 * user code.</p>
	 *
	 * @param <T> the expected type of the unpacked value
	 * @param l the packed data, or {@code null}
	 * @return the unpacked value, or {@code null} if {@code l} is {@code null}
	 */
	public final <T> T unpackStructure(MessageElementData l)
	{
		if (l == null)
		{
			return null;
		}

		String servicename = RobotRaconteurNode.splitQualifiedName(l.getTypeString())[0];

		ServiceFactory f = getServiceType(servicename);

		return f.<T>unpackStructure(l);
	}

	/**
	 * Unpacks a structure, pod or namedarray value and releases the packed data.
	 *
	 * <p>Same as {@link #unpackStructure(MessageElementData)}, but deletes {@code l} after
	 * unpacking. This method is normally called by generated code.</p>
	 *
	 * @param <T> the expected type of the unpacked value
	 * @param l the packed data, or {@code null}. It is deleted by this method.
	 * @return the unpacked value, or {@code null} if {@code l} is {@code null}
	 */
	public final <T> T unpackStructureDispose(MessageElementData l)
	{
		try
		{
			return this.<T>unpackStructure(l);
		}
		finally
		{
			if (l!=null) l.delete();
		}

	}

	private final <T> MessageElement packContainerValue(String name, Object data, Class<?> T_class)
	{
		if (data == null)
		{
			return null;
		}

		if (T_class == Object.class)
		{
			return MessageElementUtil.newMessageElementDispose(name, packVarType(data));
		}

		if (T_class == MultiDimArray.class)
		{
			return MessageElementUtil.newMessageElementDispose(name, packMultiDimArray((MultiDimArray)data));
		}

		if (T_class == PodMultiDimArray.class)
		{
			return MessageElementUtil.newMessageElementDispose(name, packStructure(data));
		}

		if (T_class == NamedMultiDimArray.class)
		{
			return MessageElementUtil.newMessageElementDispose(name, packStructure(data));
		}

		boolean is_array = T_class.isArray();
		if (is_array)
		{
			if (T_class.getComponentType().isPrimitive())
			{
				return MessageElementUtil.newMessageElementDispose(name, data);
			}

			if (RRPod.class.isAssignableFrom(T_class.getComponentType()))
			{
				return MessageElementUtil.newMessageElementDispose(name, packStructure(data));
			}

			return MessageElementUtil.newMessageElementDispose(name, packVarType(data));
		}

		if (RRStructure.class.isAssignableFrom(T_class) || RRPod.class.isAssignableFrom(T_class) || RRNamedArray.class.isAssignableFrom(T_class))
		{
			return MessageElementUtil.newMessageElementDispose(name, packStructure(data));
		}

		return MessageElementUtil.newMessageElementDispose(name, packVarType(data));
	}

	private final <T> MessageElement packContainerValue(int number, Object data, Class<?> T_class)
	{
		MessageElement m=null;
		try
		{
			m=packContainerValue("",data,T_class);
			m.setElementNumber(number);
			m.setElementFlags((short)( m.getElementFlags() & ~RobotRaconteurJava.getMessageElementFlags_ELEMENT_NAME_STR()));
			m.setElementFlags((short)( m.getElementFlags() | RobotRaconteurJava.getMessageElementFlags_ELEMENT_NUMBER()));

			return m;

		}
		catch(RuntimeException e)
		{
			if (m!=null) m.delete();
			throw e;
		}
	}

	private final <T> T unpackContainerValue(MessageElement e)
	{
		switch (e.getElementType())
		{
			case DataTypes_void_t:
               return null;
            case DataTypes_double_t:
            case DataTypes_single_t:
            case DataTypes_int8_t:
            case DataTypes_uint8_t:
            case DataTypes_int16_t:
            case DataTypes_uint16_t:
            case DataTypes_int32_t:
            case DataTypes_uint32_t:
            case DataTypes_int64_t:
            case DataTypes_uint64_t:
            case DataTypes_cdouble_t:
            case DataTypes_csingle_t:
            case DataTypes_bool_t:
                return (T)e.getData();
            case DataTypes_string_t:
                return (T)e.getData();
			case DataTypes_multidimarray_t:
				return (T)unpackMultiDimArrayDispose((MessageElementNestedElementList)e.getData());
			case DataTypes_pod_t:
			{
				vectorptr_messageelement m = new vectorptr_messageelement();
				try
				{
					m.add(e);
					return (T)unpackStructureDispose(new MessageElementNestedElementList(DataTypes.DataTypes_pod_array_t,e.getElementTypeName(),m));
				}
				finally
				{
					m.delete();
				}
			}
			case DataTypes_structure_t:
			case DataTypes_pod_array_t:
			case DataTypes_pod_multidimarray_t:
			case DataTypes_namedarray_array_t:
			case DataTypes_namedarray_multidimarray_t:
				return (T)unpackStructureDispose((MessageElementData)e.getData());
			default:
                    throw new DataTypeException("Invalid container data type");
		}

	}

	/**
	 * Packs a map for transmission.
	 *
	 * <p>Maps with {@code Integer} keys are packed as a Robot Raconteur {@code int32} keyed map, and
	 * maps with {@code String} keys as a {@code string} keyed map. This method is normally called by
	 * generated code.</p>
	 *
	 * @param <Tkey> the key type of the map
	 * @param <Tvalue> the value type of the map
	 * @param data the map to pack, a {@code HashMap}, or {@code null}
	 * @param Tkey_class the key class, {@code Integer.class} or {@code String.class}
	 * @param Tvalue_class the value class
	 * @return the packed data, or {@code null} if {@code data} is {@code null}
	 * @throws RuntimeException if the key type is not {@code Integer} or {@code String}
	 */
	public final <Tkey, Tvalue> Object packMapType(Object data, Class<?> Tkey_class, Class<?> Tvalue_class)
	{
		if (data == null)
		{
			return null;
		}

		if (Tkey_class == Integer.class)
		{
			vectorptr_messageelement m = new vectorptr_messageelement();
			try
			{
			java.util.HashMap<Tkey, Tvalue> ddata = (java.util.HashMap<Tkey, Tvalue>)data;

			for (java.util.Map.Entry<Tkey, Tvalue> d : ddata.entrySet())
			{
				MessageElementUtil.addMessageElementDispose(m,packContainerValue((Integer)d.getKey(), d.getValue(), Tvalue_class));
			}

			return new MessageElementNestedElementList(DataTypes.DataTypes_vector_t,"",m);
			}
			finally
			{
				m.delete();
			}

		}

		if (Tkey_class == String.class)
		{
			vectorptr_messageelement m = new vectorptr_messageelement();
			try
			{
			java.util.HashMap<Tkey, Tvalue> ddata = (java.util.HashMap<Tkey, Tvalue>)data;

			for (java.util.Map.Entry<Tkey, Tvalue> d : ddata.entrySet())
			{
				MessageElementUtil.addMessageElementDispose(m,packContainerValue((String)d.getKey(), d.getValue(), Tvalue_class));
			}

			return new MessageElementNestedElementList(DataTypes.DataTypes_dictionary_t,"",m);
			}
			finally
			{
				m.delete();
			}
		}

		throw new RuntimeException(new DataTypeException("Indexed types can only be indexed by int32 and string"));

	}


	/**
	 * Unpacks a map.
	 *
	 * <p>Returns a {@code HashMap} with {@code Integer} keys for an {@code int32} keyed map, or
	 * {@code String} keys for a {@code string} keyed map. This method is normally called by generated
	 * code.</p>
	 *
	 * @param <Tkey> the key type of the map
	 * @param <Tvalue> the value type of the map
	 * @param data the packed map data, a {@code MessageElementNestedElementList}, or {@code null}
	 * @return the unpacked map, or {@code null} if {@code data} is {@code null}
	 * @throws RuntimeException if the data is not a packed map
	 */
	public final <Tkey, Tvalue> Object unpackMapType(Object data)
	{
		if (data == null)
		{
			return null;
		}

		if (((MessageElementData)data).getTypeID() == DataTypes.DataTypes_vector_t)
		{
			java.util.HashMap<Integer, Tvalue> o = new java.util.HashMap<Integer, Tvalue>();

			MessageElementNestedElementList cdata = (MessageElementNestedElementList)data;
			vectorptr_messageelement m=cdata.getElements();
			try
			{
			for (int i=0; i<m.size(); i++)
			{
				MessageElement e=m.get(i);
				try
				{
					o.put(MessageElementUtil.getMessageElementNumber(e), (Tvalue)unpackContainerValue(e));
				}
				finally
				{
					if (e!=null) e.delete();
				}
			}
			return o;
			}
			finally
			{
				if (m!=null) m.delete();
			}
		}
		else if (((MessageElementData)data).getTypeID() == DataTypes.DataTypes_dictionary_t)
		{
			java.util.HashMap<String, Tvalue> o = new java.util.HashMap<String, Tvalue>();

			MessageElementNestedElementList cdata = (MessageElementNestedElementList)data;
			vectorptr_messageelement m=cdata.getElements();
			try
			{
			for (int i=0; i<m.size(); i++)
			{
				MessageElement e=m.get(i);
				try
				{
					o.put(e.getElementName(), (Tvalue)unpackContainerValue(e));
				}
				finally
				{
					if (e!=null) e.delete();
				}
			}
			return o;
			}
			finally
			{
				if (m!=null) m.delete();
			}
		}
		else
		{
			throw new RuntimeException(new DataTypeException("Indexed types can only be indexed by int32 and string"));
		}

	}

	//List types

	/**
	 * Unpacks a map and releases the packed data.
	 *
	 * <p>Same as {@link #unpackMapType(Object)}, but deletes {@code data} after unpacking. This method
	 * is normally called by generated code.</p>
	 *
	 * @param <Tkey> the key type of the map
	 * @param <Tvalue> the value type of the map
	 * @param data the packed map data, or {@code null}. It is deleted by this method.
	 * @return the unpacked map, or {@code null} if {@code data} is {@code null}
	 */
	public final <Tkey, Tvalue> Object unpackMapTypeDispose(Object data)
	{
		try
		{
			return this.<Tkey,Tvalue>unpackMapType(data);
		}
		finally
		{
			if (data !=null)
			{
			if (data instanceof MessageElementData)
			{
				((MessageElementData)data).delete();
			}
			}
		}
	}

	/**
	 * Packs a list for transmission.
	 *
	 * <p>This method is normally called by generated code.</p>
	 *
	 * @param <Tvalue> the value type of the list
	 * @param data the {@code java.util.List} to pack, or {@code null}
	 * @param Tvalue_class the value class
	 * @return the packed data, or {@code null} if {@code data} is {@code null}
	 */
	public final <Tvalue> Object packListType(Object data,Class<?> Tvalue_class)
	{
		if (data == null)
		{
			return null;
		}
		DataTypes stype;

		vectorptr_messageelement m = new vectorptr_messageelement();
		try
		{
		java.util.List< Tvalue> ddata = (java.util.List<Tvalue>)data;

		int count=0;
		for (Tvalue d : ddata)
		{
			MessageElementUtil.addMessageElementDispose(m,packContainerValue(count, d, Tvalue_class));

			count++;
		}

		return new MessageElementNestedElementList(DataTypes.DataTypes_list_t,"",m);
		}
		finally
		{
			m.delete();
		}

	}


	/**
	 * Unpacks a list.
	 *
	 * <p>This method is normally called by generated code.</p>
	 *
	 * @param <Tvalue> the value type of the list
	 * @param data the packed list data, a {@code MessageElementNestedElementList}, or {@code null}
	 * @return the unpacked {@code java.util.List}, or {@code null} if {@code data} is {@code null}
	 */
	public final <Tvalue> Object unpackListType(Object data)
	{
		if (data == null)
		{
			return null;
		}


			java.util.List<Tvalue> o = new java.util.ArrayList<Tvalue>();

			MessageElementNestedElementList cdata = (MessageElementNestedElementList)data;

			vectorptr_messageelement m=cdata.getElements();
			try
			{
			for (int i=0; i<m.size(); i++)
			{
				MessageElement e=m.get(i);
				if (MessageElementUtil.getMessageElementNumber(e) != i)
					throw new DataTypeException("Error in list format");
				try
				{
					o.add((Tvalue)unpackContainerValue(e));
				}
				finally
				{
					e.delete();
				}
			}
			return o;
			}
			finally
			{
				if (m!=null) m.delete();
			}
	}

	/**
	 * Unpacks a list and releases the packed data.
	 *
	 * <p>Same as {@link #unpackListType(Object)}, but deletes {@code data} after unpacking. This
	 * method is normally called by generated code.</p>
	 *
	 * @param <Tvalue> the value type of the list
	 * @param data the packed list data, or {@code null}. It is deleted by this method.
	 * @return the unpacked {@code java.util.List}, or {@code null} if {@code data} is {@code null}
	 */
	public final <Tvalue> Object unpackListTypeDispose(Object data)
	{
		try
		{
			return this.<Tvalue>unpackListType(data);
		}
		finally
		{
			if (data!=null)
			{
			if (data instanceof MessageElementData)
			{
				((MessageElementData)data).delete();
			}
			}
		}


	}


	/**
	 * Packs a {@code varvalue} for transmission.
	 *
	 * <p>This can handle any type supported by the node, including numbers, numeric arrays,
	 * strings, maps, lists, multidimensional arrays, structures, pods and namedarrays.</p>
	 *
	 * @param data the data to pack, or {@code null}
	 * @return the packed data for use with {@link MessageElement}, or {@code null} if {@code data} is
	 *     {@code null}
	 * @throws RuntimeException a {@code DataTypeException} if the type of {@code data} is not supported
	 */
	public final Object packVarType(Object data)
	{
		if (data == null)
		{
			return null;
		}

		if (data instanceof java.util.Map<?, ?>)
		{
			Map<?,?> datamap=(Map<?,?>)(data);
			if (datamap.size()==0)
			{
				return packMapType(data, Integer.class, Object.class);
			}
			else
			{
			Class<?> Tkey=datamap.keySet().iterator().next().getClass();
			if (Tkey==Integer.class)
			{
				return packMapType(data, Integer.class, Object.class);
			}
			else if (Tkey==String.class)
			{
				return packMapType(data, String.class, Object.class);
			}
			else
			{
				throw new RuntimeException(new DataTypeException("Could not pack varvalue"));
			}
			}
		}

		if (data instanceof java.util.List<?>)
		{
			return packListType(data, Object.class);
		}

		if (data instanceof MultiDimArray)
		{
			return packMultiDimArray((MultiDimArray)data);
		}

		if (data instanceof PodMultiDimArray)
		{
			return packStructure(data);
		}

		if (data instanceof NamedMultiDimArray)
		{
			return packStructure(data);
		}

		if (data instanceof RRStructure || data instanceof RRPod || data instanceof RRPod[])
		{
			return packStructure(data);
		}

		if (data instanceof RRNamedArray || data instanceof RRNamedArray[])
		{
			return packStructure(data);
		}

		if (data instanceof String)
		{
			return data;
		}

		if (data instanceof Number || data instanceof byte[] || data instanceof short[] || data instanceof int[] || data instanceof long[]
			|| data instanceof double[] || data instanceof float[]
		    || data instanceof UnsignedByte || data instanceof UnsignedBytes || data instanceof UnsignedShort || data instanceof UnsignedShorts
			|| data instanceof UnsignedInt || data instanceof UnsignedInts
			|| data instanceof UnsignedLong || data instanceof UnsignedLongs || data instanceof CDouble || data instanceof CDouble[]
			|| data instanceof CSingle || data instanceof CSingle[] || data instanceof Boolean || data instanceof boolean[]
			 )
		{
			return data;
		}

		throw new DataTypeException("Could not pack varvalue");
	}

	/**
	 * Unpacks a {@code varvalue} from a message element.
	 *
	 * <p>This can unpack any type supported by the node.</p>
	 *
	 * @param me the message element containing the data, or {@code null}
	 * @return the unpacked data, or {@code null} if {@code me} is {@code null}
	 * @throws RuntimeException a {@code DataTypeException} if the element type is not supported
	 */
	public final Object unpackVarType(MessageElement me)
	{
		if (me == null)
		{
			return null;
		}

		switch (me.getElementType())
		{
			case DataTypes_void_t:
               return null;
            case DataTypes_double_t:
            case DataTypes_single_t:
            case DataTypes_int8_t:
            case DataTypes_uint8_t:
            case DataTypes_int16_t:
            case DataTypes_uint16_t:
            case DataTypes_int32_t:
            case DataTypes_uint32_t:
            case DataTypes_int64_t:
            case DataTypes_uint64_t:
            case DataTypes_cdouble_t:
            case DataTypes_csingle_t:
            case DataTypes_bool_t:
                return me.getData();
            case DataTypes_string_t:
                return me.getData();
			case DataTypes_multidimarray_t:
				return unpackMultiDimArrayDispose((MessageElementNestedElementList)me.getData());
			case DataTypes_pod_t:
			{
				vectorptr_messageelement m = new vectorptr_messageelement();
				try
				{
					m.add(me);
					return (Object)unpackStructureDispose(new MessageElementNestedElementList(DataTypes.DataTypes_pod_array_t,me.getElementTypeName(),m));
				}
				finally
				{
					m.delete();
				}
			}
			case DataTypes_structure_t:
			case DataTypes_pod_array_t:
			case DataTypes_pod_multidimarray_t:
			case DataTypes_namedarray_array_t:
			case DataTypes_namedarray_multidimarray_t:
				return unpackStructureDispose((MessageElementData)me.getData());
			case DataTypes_vector_t:
				return this.<Integer, Object>unpackMapType(me.getData());
			case DataTypes_dictionary_t:
				return this.<String, Object>unpackMapType(me.getData());
			case DataTypes_list_t:
				return this.<Object>unpackListType(me.getData());
			default:
                throw new DataTypeException("Invalid varvalue data type");

		}
	}

	/**
	 * Unpacks a {@code varvalue} from a message element and releases the element.
	 *
	 * <p>Same as {@link #unpackVarType(MessageElement)}, but deletes {@code me} after unpacking.</p>
	 *
	 * @param me the message element containing the data, or {@code null}. It is deleted by this
	 *     method.
	 * @return the unpacked data, or {@code null} if {@code me} is {@code null}
	 */
	public final Object unpackVarTypeDispose(MessageElement me)
	{
		try
		{
			return unpackVarType(me);
		}
		finally
		{
			if (me!=null)
			{
				me.delete();

			}
		}

	}



	/**
	 * Packs a numeric multidimensional array for transmission.
	 *
	 * @param array the array to pack, or {@code null}
	 * @return the packed array for use with {@link MessageElement}, or {@code null} if {@code array}
	 *     is {@code null}
	 */
	public final MessageElementNestedElementList packMultiDimArray(MultiDimArray array)
	{
		if (array == null)
		{
			return null;
		}
		vectorptr_messageelement l = new vectorptr_messageelement();
		try
		{
		MessageElementUtil.addMessageElementDispose(l,"dims", new UnsignedInts(array.dims));
		MessageElementUtil.addMessageElementDispose(l,"array", array.array);

		return new MessageElementNestedElementList(DataTypes.DataTypes_multidimarray_t,"",l);
		}
		finally
		{
		l.delete();
		}


	}

	/**
	 * Unpacks a numeric multidimensional array.
	 *
	 * @param marray the packed array to unpack, or {@code null}
	 * @return the unpacked multidimensional array, or {@code null} if {@code marray} is {@code null}
	 */
	public final MultiDimArray unpackMultiDimArray(MessageElementNestedElementList marray)
	{
		if (marray == null)
		{
			return null;
		}

		vectorptr_messageelement marrayElements=marray.getElements();
		try
		{
		MultiDimArray m = new MultiDimArray();
		m.dims = (MessageElementUtil.<UnsignedInts>findElementAndCast(marrayElements, "dims")).value;
		m.array = (MessageElementUtil.<Object>findElementAndCast(marrayElements, "array"));
		return m;
		}
		finally
		{
			if (marrayElements!=null) marrayElements.delete();
		}


	}

	/**
	 * Unpacks a numeric multidimensional array and releases the packed data.
	 *
	 * <p>Same as {@link #unpackMultiDimArray(MessageElementNestedElementList)}, but deletes
	 * {@code marray} after unpacking.</p>
	 *
	 * @param marray the packed array to unpack, or {@code null}. It is deleted by this method.
	 * @return the unpacked multidimensional array, or {@code null} if {@code marray} is {@code null}
	 */
	public final MultiDimArray unpackMultiDimArrayDispose(MessageElementNestedElementList marray)
	{
		try
		{
			return unpackMultiDimArray(marray);
		}
		finally
		{
			if (marray!=null) marray.delete();
		}

	}

	/**
	 * Requests an exclusive access lock on a service object.
	 *
	 * <p>Called by clients to request an exclusive lock on a service object and all of its
	 * sub-objects ({@code objref} members) in the service. The exclusive access lock prevents other
	 * users ("User" lock) or other client connections ("Session" lock) from interacting with the
	 * objects.</p>
	 *
	 * @param obj the object to lock. Must be returned by {@code connectService()} or by an
	 *     {@code objref} member.
	 * @param flags selects either a "User" or a "Session" lock
	 * @return {@code "OK"} on success
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final String requestObjectLock(Object obj, RobotRaconteurObjectLockFlags flags)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Can only lock object opened through Robot Raconteur");
		}
		ServiceStub s = (ServiceStub)obj;

		return _RequestObjectLock(s.rr_innerstub, flags);


	}



	/**
	 * Releases an exclusive access lock.
	 *
	 * <p>The object must have been locked previously using
	 * {@link #requestObjectLock(Object, RobotRaconteurObjectLockFlags)} or
	 * {@code asyncRequestObjectLock()}.</p>
	 *
	 * @param obj the object previously locked
	 * @return {@code "OK"} on success
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final String releaseObjectLock(Object obj)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Can only unlock object opened through Robot Raconteur");
		}
		ServiceStub s = (ServiceStub)obj;

		return _ReleaseObjectLock(s.rr_innerstub);


	}

	/**
	 * Asynchronously requests an exclusive access lock on a service object.
	 *
	 * <p>Same as {@link #requestObjectLock(Object, RobotRaconteurObjectLockFlags)} but
	 * asynchronous.</p>
	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
	 *
	 * @param obj the object to lock. Must be returned by {@code connectService()} or by an
	 *     {@code objref} member.
	 * @param flags selects either a "User" or a "Session" lock
	 * @param handler called when the operation completes. It receives {@code "OK"} and {@code null}
	 *     on success, or {@code null} and the exception on failure.
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void asyncRequestObjectLock(Object obj, RobotRaconteurObjectLockFlags flags, Action2<String,RuntimeException> handler)
	{
		asyncRequestObjectLock(obj,flags,handler,-1);
	}

	/**
	 * Asynchronously requests an exclusive access lock on a service object.
	 *
	 * <p>Same as {@link #requestObjectLock(Object, RobotRaconteurObjectLockFlags)} but
	 * asynchronous.</p>
	 *
	 * @param obj the object to lock. Must be returned by {@code connectService()} or by an
	 *     {@code objref} member.
	 * @param flags selects either a "User" or a "Session" lock
	 * @param handler called when the operation completes. It receives {@code "OK"} and {@code null}
	 *     on success, or {@code null} and the exception on failure.
	 * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void asyncRequestObjectLock(Object obj, RobotRaconteurObjectLockFlags flags, Action2<String,RuntimeException> handler, int timeout)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Can only lock object opened through Robot Raconteur");
		}
		ServiceStub s = (ServiceStub)obj;

		AsyncStringReturnDirectorImpl h=new AsyncStringReturnDirectorImpl(handler);
		int id=RRObjectHeap.addObject(h);
		_AsyncRequestObjectLock(s.rr_innerstub, flags,timeout,h,id);
	}

	/**
	 * Asynchronously releases an exclusive access lock.
	 *
	 * <p>Same as {@link #releaseObjectLock(Object)} but asynchronous.</p>
	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
	 *
	 * @param obj the object previously locked
	 * @param handler called when the operation completes. It receives {@code "OK"} and {@code null}
	 *     on success, or {@code null} and the exception on failure.
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void asyncReleaseObjectLock(Object obj, Action2<String,RuntimeException> handler)
	{
		asyncReleaseObjectLock(obj,handler,-1);
	}

	/**
	 * Asynchronously releases an exclusive access lock.
	 *
	 * <p>Same as {@link #releaseObjectLock(Object)} but asynchronous.</p>
	 *
	 * @param obj the object previously locked
	 * @param handler called when the operation completes. It receives {@code "OK"} and {@code null}
	 *     on success, or {@code null} and the exception on failure.
	 * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void asyncReleaseObjectLock(Object obj, Action2<String,RuntimeException> handler, int timeout)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Can only lock object opened through Robot Raconteur");
		}
		ServiceStub s = (ServiceStub)obj;

		AsyncStringReturnDirectorImpl h=new AsyncStringReturnDirectorImpl(handler);
		int id=RRObjectHeap.addObject(h);
		_AsyncReleaseObjectLock(s.rr_innerstub, timeout,h,id);
	}

	/**
	 * Creates a monitor lock on a service object, waiting with no timeout.
	 *
	 * <p>Same as {@link #monitorEnter(Object, int)} with {@link #RR_TIMEOUT_INFINITE}.</p>
	 *
	 * @param obj the object to lock
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public void monitorEnter(Object obj)
	{
		monitorEnter(obj, -1);
	}

	/**
	 * Creates a monitor lock on a service object.
	 *
	 * <p>Monitor locks are intended for short operations that require guarding to prevent races,
	 * corruption or other concurrency problems. Monitors emulate a single thread locking the service
	 * object. Release the lock with {@link #monitorExit(Object)}, normally in a {@code finally}
	 * block.</p>
	 *
	 * <p>Monitor locks do not lock any sub-objects ({@code objref}).</p>
	 *
	 * @param obj the object to lock
	 * @param timeout the timeout in milliseconds to acquire the monitor lock, or
	 *     {@link #RR_TIMEOUT_INFINITE}
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void monitorEnter(Object obj, int timeout)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Only service stubs can be monitored by RobotRaconteurNode");
		}
		ServiceStub s = (ServiceStub)obj;

		_MonitorEnter(s.rr_innerstub, timeout);
	}

	/**
	 * Releases a monitor lock.
	 *
	 * @param obj the object previously locked by {@link #monitorEnter(Object, int)}
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final void monitorExit(Object obj)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Only service stubs can be monitored by RobotRaconteurNode");
		}
		ServiceStub s = (ServiceStub)obj;

		_MonitorExit(s.rr_innerstub);
	}

	/**
	 * Uses discovery to find available services by service type.
	 *
	 * <p>Finds available services based on a service type. This service type is the type of the root
	 * object, for example {@code com.robotraconteur.robotics.robot.Robot}. This process updates the
	 * detected node cache.</p>
	 *
	 * @param servicetype the service type to find, for example
	 *     {@code com.robotraconteur.robotics.robot.Robot}
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @return the detected services
	 */
	public final ServiceInfo2[] findServiceByType(String servicetype, String[] transportschemes)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}
		vectorserviceinfo2wrapped i = RobotRaconteurJava.wrappedFindServiceByType(this, servicetype, s);

		java.util.ArrayList<ServiceInfo2> o = new java.util.ArrayList<ServiceInfo2>();
		for (int j=0; j<i.size(); j++)
		{
			ServiceInfo2Wrapped i2=i.get(j);
			ServiceInfo2 i3 = new ServiceInfo2(i2);
			o.add(i3);
		}

		return o.toArray(new ServiceInfo2[0]);
	}

	/**
	 * Finds nodes on the network with a specified NodeID.
	 *
	 * <p>Updates the discovery cache and finds nodes with the specified NodeID. This method returns
	 * unverified cache information.</p>
	 *
	 * @param id the NodeID to find
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @return the detected nodes
	 */
	public final NodeInfo2[] findNodeByID(NodeID id, String[] transportschemes)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}
		vectornodeinfo2 i = RobotRaconteurJava.wrappedFindNodeByID(this, id, s);

		java.util.ArrayList<NodeInfo2> o = new java.util.ArrayList<NodeInfo2>();
		for (int j=0; j<i.size(); j++)
		{
			WrappedNodeInfo2 i2=i.get(j);
			NodeInfo2 i3 = new NodeInfo2(i2);
			o.add(i3);
		}

		return o.toArray(new NodeInfo2[0]);
	}

	/**
	 * Finds nodes on the network with a specified NodeName.
	 *
	 * <p>Updates the discovery cache and finds nodes with the specified NodeName. This method returns
	 * unverified cache information.</p>
	 *
	 * @param name the NodeName to find
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @return the detected nodes
	 */
	public final NodeInfo2[] findNodeByName(String name, String[] transportschemes)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}
		vectornodeinfo2 i = RobotRaconteurJava.wrappedFindNodeByName(this, name, s);

		java.util.ArrayList<NodeInfo2> o = new java.util.ArrayList<NodeInfo2>();
		for (int j=0; j<i.size(); j++)
		{
			WrappedNodeInfo2 i2=i.get(j);
			NodeInfo2 i3 = new NodeInfo2(i2);
			o.add(i3);
		}

		return o.toArray(new NodeInfo2[0]);
	}


	/**
	 * Registers a service for clients to connect to, without a security policy.
	 *
	 * <p>Same as {@link #registerService(String, String, Object, ServiceSecurityPolicy)} with a
	 * {@code null} policy.</p>
	 *
	 * @param name the name of the service. Must follow member naming rules.
	 * @param servicetype the name of the service definition containing the object type. Do not
	 *     include the object type.
	 * @param obj the root object of the service
	 * @return the new {@link ServerContext}. It is owned by the node, so the return value can be
	 *     ignored.
	 */
	public ServerContext registerService(String name, String servicetype, Object obj)
	{
		return registerService(name, servicetype, obj, null);
	}

	/**
	 * Registers a service for clients to connect to.
	 *
	 * <p>The supplied object becomes the root object in the service. Clients may access other objects
	 * using {@code objref} members. The name of the service must follow the naming rules of Robot
	 * Raconteur member names. A service is closed using {@code closeService()} or when
	 * {@link #shutdown()} is called.</p>
	 *
	 * <p>Multiple services can be registered within the same node. Service names within a single node
	 * must be unique.</p>
	 *
	 * @param name the name of the service. Must follow member naming rules.
	 * @param servicetype the name of the service definition containing the object type. Do not
	 *     include the object type.
	 * @param obj the root object of the service
	 * @param policy an optional security policy for the service to control authentication and other
	 *     security functions, or {@code null}
	 * @return the new {@link ServerContext}. It is owned by the node, so the return value can be
	 *     ignored.
	 */
	public final ServerContext registerService(String name, String servicetype, Object obj, ServiceSecurityPolicy policy)
	{
		ServiceSkel skel = getServiceType(servicetype).createSkel(obj);
		int id = RRObjectHeap.addObject(skel);
		skel.innerskelid = id;
		WrappedRRObject o = new WrappedRRObject(skel.getRRType(), skel, id);
		return _RegisterService(name, servicetype, o,policy);
	}

    /**
     * Returns the current time in the UTC time zone.
     *
     * <p>Uses the internal node clock to get the current time in UTC. This normally uses the system
     * clock, but may use simulation time in certain circumstances.</p>
     *
     * @return the current UTC time
     */
    public TimeSpec nowUTC()
  {
	  return _NowUTC();

  }

	/**
	 * Returns the current node time.
	 *
	 * <p>UTC time is not monotonic, because of leap seconds and the possibility of the system clock
	 * being changed by the user. For real-time systems this is unacceptable and can lead to system
	 * instability. The "node time" used by Robot Raconteur is synchronized to UTC at startup, and then
	 * increases steadily from that initial time. It ignores changes to the system clock and
	 * corrections such as leap seconds.</p>
	 *
	 * @return the current node time
	 */
	public TimeSpec nowNodeTime()
  {
	  return _NowNodeTime();

  }

	/**
	 * Returns the sync time of the node in UTC.
	 *
	 * <p>The node synchronizes its clock with the system time in UTC when the node is initialized.
	 * After this time, a steady clock is used. This prevents the clock from jumping forward and back
	 * in time. It is no longer updated by changes in the system time.</p>
	 *
	 * <p>If an external high precision clock source such as PTP is available, that clock is used in
	 * place of the system and steady clocks.</p>
	 *
	 * @return the node sync time in UTC
	 */
	public TimeSpec nodeSyncTimeUTC()
	{
		return _NodeSyncTimeUTC();
	}

	/**
	 * Returns the sync time of the node as a {@link TimeSpec}.
	 *
	 * <p>See {@link #nodeSyncTimeUTC()}.</p>
	 *
	 * @return the node sync time
	 */
	public TimeSpec nodeSyncTimeSpec()
	{
		return _NodeSyncTimeSpec();
	}

	/**
	 * Returns the current node time as a {@link TimeSpec}.
	 *
	 * <p>See {@link #nowNodeTime()}.</p>
	 *
	 * @return the current node time
	 */
	public TimeSpec nowTimeSpec()
	{
		return _NowTimeSpec();
	}

  /**
   * Returns an {@code objref} as a specific type.
   *
   * <p>Robot Raconteur service object types are polymorphic using inheritance, meaning that an object
   * may be represented using multiple object types. {@code objref} members attempt to return the
   * relevant type, but it is sometimes necessary to request a specific type for an
   * {@code objref}.</p>
   *
   * <p>This method returns the object from an {@code objref} as the specified type, or throws an
   * exception if the type is invalid.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param objecttype the desired service object type
   * @return the object with the specified type. Must be cast to the desired type.
   * @throws UnsupportedOperationException if {@code obj} is not a service object reference
   */
  public final Object findObjRefTyped(Object obj, String objref, String objecttype)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Only service stubs can have objref");
		}
		ServiceStub s = (ServiceStub)obj;

		return s.findObjRefTyped(objref,objecttype);
	}

	/**
	 * Returns an indexed {@code objref} as a specific type.
	 *
	 * <p>Same as {@link #findObjRefTyped(Object, String, String)} but includes an {@code objref}
	 * index.</p>
	 *
	 * @param obj the object with the desired {@code objref}
	 * @param objref the name of the {@code objref} member
	 * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
	 *     {@code int32} index type.
	 * @param objecttype the desired service object type
	 * @return the object with the specified type. Must be cast to the desired type.
	 * @throws UnsupportedOperationException if {@code obj} is not a service object reference
	 */
	public final Object findObjRefTyped(Object obj, String objref, String index, String objecttype)
	{
		if (!(obj instanceof ServiceStub))
		{
			throw new UnsupportedOperationException("Only service stubs can have objref");
		}
		ServiceStub s = (ServiceStub)obj;

		return s.findObjRefTyped(objref,index,objecttype);
	}

	//Typemap end

	/**
	 * Shuts down the node.
	 *
	 * <p>Called automatically by {@link ClientNodeSetup} and {@link ServerNodeSetup}.</p>
	 *
	 * <p>The node must be shut down before the program exits to avoid crashes and other undefined
	 * behavior. Use of {@link ClientNodeSetup} or {@link ServerNodeSetup} is recommended to manage the
	 * node lifecycle. This method does the following:</p>
	 * <ol>
	 * <li>Closes all services and releases all service objects</li>
	 * <li>Closes all client connections</li>
	 * <li>Shuts down discovery</li>
	 * <li>Shuts down all transports</li>
	 * <li>Notifies all shutdown listeners</li>
	 * <li>Releases all periodic cleanup task listeners</li>
	 * <li>Shuts down and releases the thread pool</li>
	 * </ol>
	 */
	public final void shutdown()
	{
		this._Shutdown();
		RRNativeObjectHeapSupport.set_Support(null);
	}


	// Give the client listener the stub once the connection completes, as connectService does
	private static Action2<Object,RuntimeException> asyncConnectServiceSetListenerStub(final ClientServiceListenerDirectorJava listener2, final Action2<Object,RuntimeException> handler)
	{
		if (listener2 == null)
		{
			return handler;
		}
		return new Action2<Object,RuntimeException>() {
			public void action(Object stub, RuntimeException err)
			{
				if (stub instanceof ServiceStub)
				{
					listener2.stub = (ServiceStub)stub;
				}
				handler.action(stub, err);
			}
		};
	}

	/**
	 * Asynchronously creates a client connection to a remote service using a URL.
	 *
	 * <p>Same as {@code connectService()} but asynchronous. See
	 * {@link #connectService(String, String, Map, Action3, String)} for more details on client
	 * connections.</p>
	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
	 *
	 * @param url the URL of the service to connect
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param listener optional listener called on client events, or {@code null}. It receives the
	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
	 *     recommended.
	 * @param handler called when the operation completes. It receives the root object reference of
	 *     the connected service and {@code null} on success, or {@code null} and the exception on failure.
	 */
	public final void asyncConnectService(String url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype, Action2<Object,RuntimeException> handler)
  {
	  asyncConnectService(url,username,credentials,listener,objecttype,handler,-1);
  }

  	/**
  	 * Asynchronously creates a client connection to a remote service using a URL.
  	 *
  	 * <p>Same as {@code connectService()} but asynchronous. See
  	 * {@link #connectService(String, String, Map, Action3, String)} for more details on client
  	 * connections.</p>
  	 *
  	 * @param url the URL of the service to connect
  	 * @param username optional username for authentication, or {@code null}
  	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
  	 *     often contain a {@code "password"} or token entry.
  	 * @param listener optional listener called on client events, or {@code null}. It receives the
  	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
  	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
  	 *     recommended.
  	 * @param handler called when the operation completes. It receives the root object reference of
  	 *     the connected service and {@code null} on success, or {@code null} and the exception on failure.
  	 * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
  	 */
  	public final void asyncConnectService(String url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype, Action2<Object,RuntimeException> handler, int timeout)
	{
		MessageElementData credentials2 = null;
		try
		{
			if (username == null)
			{
				username = "";
			}
			if (credentials != null)
			{
				credentials2 = (MessageElementData)packVarType(credentials);
			}

			ClientServiceListenerDirectorJava listener2 = null;
			if (listener != null)
			{


				listener2 = new ClientServiceListenerDirectorJava(listener);
				listener2.setObjectheapid(RRObjectHeap.addObject(listener2));
			}

			if (objecttype==null) objecttype="";

			AsyncStubReturnDirectorImpl<Object> h=new AsyncStubReturnDirectorImpl<Object>(asyncConnectServiceSetListenerStub(listener2, handler));
			int id1=RRObjectHeap.addObject(h);

			_AsyncConnectService(url, username, credentials2, listener2, objecttype,timeout,h,id1);
		}
		finally
		{
			if (credentials2!=null) credentials2.delete();
		}

	}

  	/**
  	 * Asynchronously creates a client connection to a remote service using one or more candidate URLs.
  	 *
  	 * <p>Same as {@code connectService()} but asynchronous. See
  	 * {@link #connectService(String, String, Map, Action3, String)} for more details on client
  	 * connections.</p>
  	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
  	 *
  	 * @param url the candidate URLs of the service to connect
  	 * @param username optional username for authentication, or {@code null}
  	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
  	 *     often contain a {@code "password"} or token entry.
  	 * @param listener optional listener called on client events, or {@code null}. It receives the
  	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
  	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
  	 *     recommended.
  	 * @param handler called when the operation completes. It receives the root object reference of
  	 *     the connected service and {@code null} on success, or {@code null} and the exception on failure.
  	 */
  	public final void asyncConnectService(String[] url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype, Action2<Object,RuntimeException> handler)
    {
  	  asyncConnectService(url,username,credentials,listener,objecttype,handler,-1);
    }

  	/**
  	 * Asynchronously creates a client connection to a remote service using one or more candidate URLs.
  	 *
  	 * <p>Same as {@code connectService()} but asynchronous. See
  	 * {@link #connectService(String, String, Map, Action3, String)} for more details on client
  	 * connections.</p>
  	 *
  	 * @param url the candidate URLs of the service to connect
  	 * @param username optional username for authentication, or {@code null}
  	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
  	 *     often contain a {@code "password"} or token entry.
  	 * @param listener optional listener called on client events, or {@code null}. It receives the
  	 *     client stub, the {@link ClientServiceListenerEventType} and an event-specific parameter.
  	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
  	 *     recommended.
  	 * @param handler called when the operation completes. It receives the root object reference of
  	 *     the connected service and {@code null} on success, or {@code null} and the exception on failure.
  	 * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
  	 */
  	public final void asyncConnectService(String[] url, String username, Map<String, Object> credentials, Action3<ServiceStub, ClientServiceListenerEventType, Object> listener, String objecttype, Action2<Object,RuntimeException> handler, int timeout)
	{
		MessageElementData credentials2 = null;
		try
		{
			if (username == null)
			{
				username = "";
			}
			if (credentials != null)
			{
				credentials2 = (MessageElementData)packVarType(credentials);
			}

			ClientServiceListenerDirectorJava listener2 = null;
			if (listener != null)
			{


				listener2 = new ClientServiceListenerDirectorJava(listener);
				listener2.setObjectheapid(RRObjectHeap.addObject(listener2));
			}

			if (objecttype==null) objecttype="";

			AsyncStubReturnDirectorImpl<Object> h=new AsyncStubReturnDirectorImpl<Object>(asyncConnectServiceSetListenerStub(listener2, handler));
			int id1=RRObjectHeap.addObject(h);

			vectorstring url1=new vectorstring();
			for (int i=0; i<url.length; i++)
			{
				url1.add(url[i]);
			}
			_AsyncConnectService(url1, username, credentials2, listener2, objecttype,timeout,h,id1);
		}
		finally
		{
			if (credentials2!=null) credentials2.delete();
		}

	}

  	/**
  	 * Asynchronously disconnects a client connection to a service.
  	 *
  	 * <p>Same as {@link #disconnectService(Object)} but asynchronous.</p>
  	 *
  	 * @param obj the root object of the client connection to disconnect
  	 * @param handler called when the disconnect completes
  	 * @param timeout timeout in milliseconds. The current implementation does not use this value.
  	 */
  	public final void asyncDisconnectService(Object obj, Action handler, int timeout)
  	{
  		ServiceStub stub = (ServiceStub)obj;
        AsyncVoidNoErrReturnDirectorImpl h = new AsyncVoidNoErrReturnDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
        _AsyncDisconnectService(stub.rr_innerstub,h,id);
  	}

	private class AsyncServiceInfo2DirectorImpl extends AsyncServiceInfo2VectorReturnDirector
  {
	  protected Action1<ServiceInfo2[]> handler_func;

	  public AsyncServiceInfo2DirectorImpl(Action1<ServiceInfo2[]> handler_func)
	  {
		  this.handler_func=handler_func;
	  }

	  @Override
	  public void handler(vectorserviceinfo2wrapped i)
	  {
		  try
		  {

		  java.util.ArrayList<ServiceInfo2> o=new java.util.ArrayList<ServiceInfo2>();
		  ServiceInfo2[] o2=new ServiceInfo2[0];
		  try
		  {
			  for (int ii=0; ii!=i.size(); ii++)
			  {
				  o.add(new ServiceInfo2(i.get(ii)));
			  }

			  o2=o.toArray(new ServiceInfo2[0]);
		  }
		  catch (Exception e)
		  {
			  handler_func.action(new ServiceInfo2[0]);
			  return;
		  }

		  handler_func.action(o2);
		  }
		  catch (Exception e)
		{
			MessageEntry merr = new MessageEntry();
			RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
			RRDirectorExceptionHelper.setError(merr,RRDirectorExceptionHelper.exceptionToStackTraceString(e));
			merr.delete();
		}
	  }


  }

  private class AsyncNodeInfo2DirectorImpl extends AsyncNodeInfo2VectorReturnDirector
  {
	  protected Action1<NodeInfo2[]> handler_func;

	  public AsyncNodeInfo2DirectorImpl(Action1<NodeInfo2[]> handler_func)
	  {
		  this.handler_func=handler_func;
	  }

	  @Override
	  public void handler(vectornodeinfo2 i)
	  {
		  try
		  {

		  java.util.ArrayList<NodeInfo2> o=new java.util.ArrayList<NodeInfo2>();
		  NodeInfo2[] o2=new NodeInfo2[0];
		  try
		  {

			  for (int ii=0; ii!=i.size(); ii++)
			  {
				  o.add(new NodeInfo2(i.get(ii)));
			  }

			  o2=o.toArray(new NodeInfo2[0]);
		  }
		  catch (Exception e)
		  {
			  handler_func.action(new NodeInfo2[0]);
			  return;
		  }

		  handler_func.action(o2);
		  }
		  catch (Exception e)
			{
				MessageEntry merr = new MessageEntry();
				RobotRaconteurExceptionUtil.exceptionToMessageEntry(e, merr);
				RRDirectorExceptionHelper.setError(merr,RRDirectorExceptionHelper.exceptionToStackTraceString(e));
				merr.delete();
			}
	  }


    }

    /**
     * Asynchronously uses discovery to find available services by service type.
     *
     * <p>Same as {@link #findServiceByType(String, String[])} but asynchronous.</p>
     * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
     *
     * @param servicetype the service type to find, for example
     *     {@code com.robotraconteur.robotics.robot.Robot}
     * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
     *     {@code "rr+local"} or {@code "rrs+tcp"}
     * @param handler called with the detected services when the operation completes
     */
    public final void asyncFindServiceByType(String servicetype, String[] transportschemes, Action1<ServiceInfo2[]> handler)
	{
	  asyncFindServiceByType(servicetype,transportschemes,handler,-1);

	}

    /**
     * Asynchronously uses discovery to find available services by service type.
     *
     * <p>Same as {@link #findServiceByType(String, String[])} but asynchronous.</p>
     *
     * @param servicetype the service type to find, for example
     *     {@code com.robotraconteur.robotics.robot.Robot}
     * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
     *     {@code "rr+local"} or {@code "rrs+tcp"}
     * @param handler called with the detected services when the operation completes
     * @param timeout timeout in milliseconds. A timeout greater than 5 seconds is not recommended.
     */
    public final void asyncFindServiceByType(String servicetype, String[] transportschemes, Action1<ServiceInfo2[]> handler, int timeout)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}

		AsyncServiceInfo2DirectorImpl h=new AsyncServiceInfo2DirectorImpl(handler);
		int id1=RRObjectHeap.addObject(h);

		RobotRaconteurJava.asyncWrappedFindServiceByType(this,servicetype, s, timeout, h, id1);


	}

    /**
     * Asynchronously finds nodes on the network with a specified NodeID.
     *
     * <p>Same as {@link #findNodeByID(NodeID, String[])} but asynchronous.</p>
     * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
     *
     * @param id the NodeID to find
     * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
     *     {@code "rr+local"} or {@code "rrs+tcp"}
     * @param handler called with the detected nodes when the operation completes
     */
    public final void asyncFindNodeByID(NodeID id, String[] transportschemes, Action1<NodeInfo2[]> handler)
	{
    	asyncFindNodeByID(id,transportschemes,handler,-1);

	}

	/**
	 * Asynchronously finds nodes on the network with a specified NodeID.
	 *
	 * <p>Same as {@link #findNodeByID(NodeID, String[])} but asynchronous.</p>
	 *
	 * @param id the NodeID to find
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @param handler called with the detected nodes when the operation completes
	 * @param timeout timeout in milliseconds. A timeout greater than 5 seconds is not recommended.
	 */
	public final void asyncFindNodeByID(NodeID id, String[] transportschemes, Action1<NodeInfo2[]> handler, int timeout)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}
		AsyncNodeInfo2DirectorImpl h=new AsyncNodeInfo2DirectorImpl(handler);
		int id1=RRObjectHeap.addObject(h);

		RobotRaconteurJava.asyncWrappedFindNodeByID(this,id, s,timeout,h,id1);


	}

	/**
	 * Asynchronously finds nodes on the network with a specified NodeName.
	 *
	 * <p>Same as {@link #findNodeByName(String, String[])} but asynchronous.</p>
	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
	 *
	 * @param name the NodeName to find
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @param handler called with the detected nodes when the operation completes
	 */
	public final void asyncFindNodeByName(String name, String[] transportschemes, Action1<NodeInfo2[]> handler)
	{
		asyncFindNodeByName(name,transportschemes,handler,-1);
	}

	/**
	 * Asynchronously finds nodes on the network with a specified NodeName.
	 *
	 * <p>Same as {@link #findNodeByName(String, String[])} but asynchronous.</p>
	 *
	 * @param name the NodeName to find
	 * @param transportschemes the transport schemes to search, for example {@code "rr+tcp"},
	 *     {@code "rr+local"} or {@code "rrs+tcp"}
	 * @param handler called with the detected nodes when the operation completes
	 * @param timeout timeout in milliseconds. A timeout greater than 5 seconds is not recommended.
	 */
	public final void asyncFindNodeByName(String name, String[] transportschemes, Action1<NodeInfo2[]> handler, int timeout)
	{
		vectorstring s = new vectorstring();
		for (String s2 : transportschemes)
		{
			s.add(s2);
		}
		AsyncNodeInfo2DirectorImpl h=new AsyncNodeInfo2DirectorImpl(handler);
		int id1=RRObjectHeap.addObject(h);

		RobotRaconteurJava.asyncWrappedFindNodeByName(this, name, s,timeout,h,id1);

	}

	/**
	 * Updates the detected nodes cache.
	 *
	 * <p>The node keeps a cache of detected nodes, but this may become stale if nodes are rapidly
	 * added to and removed from the network. Call this method to update the detected nodes.</p>
	 *
	 * @param schemes the transport schemes to update, for example {@code "rr+tcp"} or
	 *     {@code "rr+local"}
	 */
	public final void updateDetectedNodes(String[] schemes)
	{
		vectorstring schemes1=new vectorstring();
		for(String s : schemes) schemes1.add(s);
		RobotRaconteurJava.wrappedUpdateDetectedNodes(this, schemes1);
	}

	/**
	 * Asynchronously updates the detected nodes cache.
	 *
	 * <p>Same as {@link #updateDetectedNodes(String[])} but asynchronous. Uses a timeout of 5000
	 * milliseconds.</p>
	 *
	 * @param schemes the transport schemes to update, for example {@code "rr+tcp"} or
	 *     {@code "rr+local"}
	 * @param handler called when the update completes
	 */
	public final void asyncUpdateDetectedNodes(String[] schemes, Action handler)
  	{
		asyncUpdateDetectedNodes(schemes, handler, 5000);
	}

	/**
	 * Asynchronously updates the detected nodes cache.
	 *
	 * <p>Same as {@link #updateDetectedNodes(String[])} but asynchronous.</p>
	 *
	 * @param schemes the transport schemes to update, for example {@code "rr+tcp"} or
	 *     {@code "rr+local"}
	 * @param handler called when the update completes
	 * @param timeout the timeout for the operation in milliseconds. This operation often runs for
	 *     the full timeout, so values less than 5 seconds are recommended.
	 */
	public final void asyncUpdateDetectedNodes(String[] schemes, Action handler, int timeout)
  	{
		vectorstring schemes1=new vectorstring();
		for(String s : schemes) schemes1.add(s);
        AsyncVoidNoErrReturnDirectorImpl h = new AsyncVoidNoErrReturnDirectorImpl(handler);
        int id = RRObjectHeap.addObject(h);
		RobotRaconteurJava.asyncWrappedUpdateDetectedNodes(this, schemes1, timeout,h,id);
  	}

	/**
	 * Returns the nodes currently detected by the transports.
	 *
	 * <p>Transports configured to listen for node discovery send detected node information to the
	 * parent node, where it is stored. Normally this information expires after one minute, and needs
	 * to be refreshed constantly.</p>
	 *
	 * <p>This node information is not verified. It is the raw discovery information received by the
	 * transports. Verification is done when the node is interrogated for service information.</p>
	 *
	 * @return the NodeIDs of the detected nodes
	 */
	public final NodeID[] getDetectedNodes()
	{
		vectorstring o1 = RobotRaconteurJava.wrappedGetDetectedNodes(this);
        NodeID[] o = new NodeID[(int)o1.size()];
        for (int i = 0; i < o.length; i++)
        {
            o[i] = new NodeID(o1.get(i));
        }
        return o;
	}

	/**
	 * Returns cached node discovery information.
	 *
	 * <p>Returns the current node information from the discovery cache. This information is
	 * unverified and is used for the first step in the discovery process.</p>
	 *
	 * @param nodeid the NodeID of the requested node
	 * @return the detected node information
	 * @throws RuntimeException if the node is not in the discovery cache
	 */
	public final NodeInfo2 getDetectedNodeCacheInfo(NodeID nodeid)
	{
		return new NodeInfo2(RobotRaconteurJava.wrappedGetDetectedNodeCacheInfo(this,nodeid));
	}

	/**
	 * Asynchronously returns an {@code objref} as a specific type.
	 *
	 * <p>Same as {@link #findObjRefTyped(Object, String, String)} but asynchronous.</p>
	 * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
	 *
	 * @param obj the object with the desired {@code objref}
	 * @param objref the name of the {@code objref} member
	 * @param objecttype the desired service object type
	 * @param handler called when the operation completes. It receives the object and {@code null} on
	 *     success, or {@code null} and the exception on failure.
	 * @throws RuntimeException if {@code obj} is not a service object reference
	 */
	public void asyncFindObjRefTyped(Object obj, String objref, String objecttype, Action2<Object,RuntimeException> handler)
  {
	asyncFindObjRefTyped(obj,objref,objecttype,handler,-1);
  }

  /**
   * Asynchronously returns an {@code objref} as a specific type.
   *
   * <p>Same as {@link #findObjRefTyped(Object, String, String)} but asynchronous.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param objecttype the desired service object type
   * @param handler called when the operation completes. It receives the object and {@code null} on
   *     success, or {@code null} and the exception on failure.
   * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjRefTyped(Object obj, String objref, String objecttype, Action2<Object,RuntimeException> handler, int timeout)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      s.asyncFindObjRefTyped(objref, objecttype, handler, timeout);
  }

  /**
   * Asynchronously returns an indexed {@code objref} as a specific type.
   *
   * <p>Same as {@link #findObjRefTyped(Object, String, String, String)} but asynchronous.</p>
   * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
   *     {@code int32} index type.
   * @param objecttype the desired service object type
   * @param handler called when the operation completes. It receives the object and {@code null} on
   *     success, or {@code null} and the exception on failure.
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjRefTyped(Object obj, String objref, String index, String objecttype, Action2<Object,RuntimeException> handler)
  {
	asyncFindObjRefTyped(obj,objref,index,objecttype,handler,-1);
  }

  /**
   * Asynchronously returns an indexed {@code objref} as a specific type.
   *
   * <p>Same as {@link #findObjRefTyped(Object, String, String, String)} but asynchronous.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
   *     {@code int32} index type.
   * @param objecttype the desired service object type
   * @param handler called when the operation completes. It receives the object and {@code null} on
   *     success, or {@code null} and the exception on failure.
   * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjRefTyped(Object obj, String objref, String index, String objecttype, Action2<Object,RuntimeException> handler, int timeout)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      s.asyncFindObjRefTyped(objref, index, objecttype,handler,timeout);
  }

  /**
   * Returns the type of a service object returned by an {@code objref} member.
   *
   * <p>Returns the fully qualified object type that would be returned by the {@code objref}
   * member.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @return the fully qualified object type
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public String findObjectType(Object obj, String objref)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      return _FindObjectType(s.rr_innerstub, objref);
  }

  /**
   * Returns the type of a service object returned by an indexed {@code objref} member.
   *
   * <p>Returns the fully qualified object type that would be returned by the indexed
   * {@code objref} member.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
   *     {@code int32} index type.
   * @return the fully qualified object type
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public String findObjectType(Object obj, String objref, String index)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      return _FindObjectType(s.rr_innerstub, objref, index);
  }

  /**
   * Asynchronously returns the type of a service object returned by an {@code objref} member.
   *
   * <p>Same as {@link #findObjectType(Object, String)} but asynchronous.</p>
   * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param handler called when the operation completes. It receives the fully qualified object type
   *     and {@code null} on success, or {@code null} and the exception on failure.
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjectType(Object obj, String objref, Action2<String,RuntimeException> handler)
  {
	asyncFindObjectType(obj,objref,handler,-1);
  }

  /**
   * Asynchronously returns the type of a service object returned by an {@code objref} member.
   *
   * <p>Same as {@link #findObjectType(Object, String)} but asynchronous.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param handler called when the operation completes. It receives the fully qualified object type
   *     and {@code null} on success, or {@code null} and the exception on failure.
   * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjectType(Object obj, String objref, Action2<String,RuntimeException> handler, int timeout)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      AsyncStringReturnDirectorImpl h = new AsyncStringReturnDirectorImpl(handler);
      int id2 = RRObjectHeap.addObject(h);
      _AsyncFindObjectType(s.rr_innerstub, objref,timeout,h,id2);
  }

  /**
   * Asynchronously returns the type of a service object returned by an indexed {@code objref}
   * member.
   *
   * <p>Same as {@link #findObjectType(Object, String, String)} but asynchronous.</p>
   * <p>Uses {@link #RR_TIMEOUT_INFINITE} for the timeout.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
   *     {@code int32} index type.
   * @param handler called when the operation completes. It receives the fully qualified object type
   *     and {@code null} on success, or {@code null} and the exception on failure.
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjectType(Object obj, String objref, String index, Action2<String, RuntimeException> handler)
  {
	asyncFindObjectType(obj,objref,index,handler,-1);
  }

  /**
   * Asynchronously returns the type of a service object returned by an indexed {@code objref}
   * member.
   *
   * <p>Same as {@link #findObjectType(Object, String, String)} but asynchronous.</p>
   *
   * @param obj the object with the desired {@code objref}
   * @param objref the name of the {@code objref} member
   * @param index the index for the {@code objref}. Convert an {@code int} to a string for the
   *     {@code int32} index type.
   * @param handler called when the operation completes. It receives the fully qualified object type
   *     and {@code null} on success, or {@code null} and the exception on failure.
   * @param timeout timeout in milliseconds, or {@link #RR_TIMEOUT_INFINITE} for no timeout
   * @throws RuntimeException if {@code obj} is not a service object reference
   */
  public void asyncFindObjectType(Object obj, String objref, String index, Action2<String, RuntimeException> handler, int timeout)
  {
      if (!(obj instanceof ServiceStub)) throw new RuntimeException("Only service stubs can have objref");
      ServiceStub s = (ServiceStub)obj;

      AsyncStringReturnDirectorImpl h = new AsyncStringReturnDirectorImpl(handler);
      int id2 = RRObjectHeap.addObject(h);
      _AsyncFindObjectType(s.rr_innerstub, objref, index, timeout, h, id2);
  }

  /**
   * Sets an exception handler.
   *
   * <p>The thread pool catches exceptions that are not caught by other logic and passes them to the
   * specified exception handler. Exceptions thrown by user handler functions are also caught and
   * passed to the handler.</p>
   *
   * @param handler the handler for uncaught exceptions, or {@code null} to clear the current handler
   */
  public void setExceptionHandler(Action1<RuntimeException> handler)
  {
	if (handler == null)
	{
		_ClearExceptionHandler();
		return;
	}
      AsyncExceptionDirectorImpl h = new AsyncExceptionDirectorImpl(handler);
      int id1 = RRObjectHeap.addObject(h);
      _SetExceptionHandler(h,id1);
  }

  /**
   * Timeout value that disables the timeout for asynchronous operations. Value is {@code -1}.
   */
  public static final int RR_TIMEOUT_INFINITE=-1;

  /**
   * Splits a qualified name into its service definition name and unqualified name.
   *
   * <p>For example, {@code com.robotraconteur.robotics.robot.Robot} is split into
   * {@code com.robotraconteur.robotics.robot} and {@code Robot}.</p>
   *
   * @param name the qualified name to split
   * @return a two-element array containing the service definition name and the unqualified name
   * @throws RuntimeException if the name is not qualified
   */
  public final static String[] splitQualifiedName(String name)
  {
	int ind=name.lastIndexOf(".");
	if (ind==-1) throw new RuntimeException("Name is not qualified");
	return new String[] {name.substring(0,ind),name.substring(ind+1)};
  }

  /**
   * Returns the Robot Raconteur qualified type name for a generated Java class.
   *
   * <p>Uses the fully qualified Java class name, removing the trailing underscores that the code
   * generator adds to package or class names that conflict with Java keywords.</p>
   *
   * @param type the Java class
   * @return the Robot Raconteur qualified type name
   */
  public final static String getTypeString(Class type)
  {
	return type.getName().replaceAll("_\\.",".").replaceAll("_$","");
  }

  /**
   * Creates a repeating timer.
   *
   * <p>Same as {@link #createTimer(int, Action1, boolean)} with {@code oneshot} set to
   * {@code false}. This normally returns a {@link WallTimer}. {@code start()} must be called after
   * the timer is created.</p>
   *
   * @param period the period of the timer in milliseconds
   * @param handler the handler to call when the timer expires
   * @return the new timer. Call {@code start()} to start it.
   */
  public final  Timer createTimer(int period, Action1<TimerEvent> handler)
  {
	return createTimer(period, handler,false);
  }

  /**
   * Creates a timer.
   *
   * <p>This normally returns a {@link WallTimer}. {@code start()} must be called after the timer is
   * created.</p>
   *
   * @param period the period of the timer in milliseconds
   * @param handler the handler to call when the timer expires
   * @param oneshot {@code true} for a one-shot timer, {@code false} for a repeating timer
   * @return the new timer. Call {@code start()} to start it.
   */
  public final Timer createTimer(int period, Action1<TimerEvent> handler, boolean oneshot)
	{
		AsyncTimerEventReturnDirectorImpl t = new AsyncTimerEventReturnDirectorImpl(handler);
		int id = RRObjectHeap.addObject(t);
		return _CreateTimer(period, oneshot, t, id);
	}

  /**
   * Downcasts a {@link RobotRaconteurException} to its specific type.
   *
   * <p>A serialized {@code RobotRaconteurException} may not be downcast correctly when it is
   * deserialized. This method finds the correct type using the registered service types, downcasts
   * the exception, and returns the correctly typed exception. If the type cannot be found,
   * {@code exp} is returned unchanged.</p>
   *
   * @param exp the exception to downcast, or {@code null}
   * @return the downcast exception
   */
  public RobotRaconteurException downCastException(RobotRaconteurException exp)
  {
      if (exp==null) return exp;
      String type = exp.error;
      if (!type.contains(".")) return exp;
      String[] stype = RobotRaconteurNode.splitQualifiedName(type);
      if (!isServiceTypeRegistered(stype[0])) return exp;
      return getServiceType(stype[0]).downCastException(exp);

  }

  /**
   * Posts an action to be executed by the node thread pool.
   *
   * @param target the action to execute
   */
  public void postToThreadPool(Action target)
  {
	AsyncVoidNoErrReturnDirectorImpl h=new AsyncVoidNoErrReturnDirectorImpl(target);
	int id = RRObjectHeap.addObject(h);
	_PostToThreadPool(h,id);

  }

  static class WrappedServiceSubscriptionFilterPredicateDirectorJava extends WrappedServiceSubscriptionFilterPredicateDirector
  {
	Func1<ServiceInfo2, Boolean> _f;

	public WrappedServiceSubscriptionFilterPredicateDirectorJava(Func1<ServiceInfo2, Boolean> f)
	{
		_f = f;
	}

	@Override
	public boolean predicate(ServiceInfo2Wrapped info)
	{
		ServiceInfo2 info2=new ServiceInfo2(info);
		return _f.func(info2);
	}

  }

  WrappedServiceSubscriptionFilter subscribeService_LoadFilter(ServiceSubscriptionFilter filter)
  {
	WrappedServiceSubscriptionFilter filter2=null;

	if (filter != null)
	{
		filter2=new WrappedServiceSubscriptionFilter();

		if (filter.ServiceNames != null)
		{
			for (int i=0; i<filter.ServiceNames.length; i++)
			{
				filter2.getServiceNames().add(filter.ServiceNames[i]);
			}
		}

		if (filter.TransportSchemes != null)
		{
			for (int i=0; i<filter.TransportSchemes.length; i++)
			{
				filter2.getTransportSchemes().add(filter.TransportSchemes[i]);
			}
		}

		filter2.setMaxConnections(filter.MaxConnections);

		if (filter.Nodes != null)
		{
			vectorptr_wrappedservicesubscriptionnode nodes2 = new vectorptr_wrappedservicesubscriptionnode();
			for(int i=0; i<filter.Nodes.length; i++)
			{
				ServiceSubscriptionFilterNode n1=filter.Nodes[i];
				if (n1==null) continue;
				WrappedServiceSubscriptionFilterNode n2=new WrappedServiceSubscriptionFilterNode();

				if (n1.NodeID != null) n2.setNodeID(n1.NodeID);

				if (n1.NodeName != null) n2.setNodeName(n1.NodeName);

				if (n1.Username != null) n2.setUsername(n1.Username);

				if (n1.Credentials != null)
				{
					n2.setCredentials((MessageElementData)packMapType(n1.Credentials, String.class, Object.class));
				}
				nodes2.add(n2);
			}

			filter2.setNodes(nodes2);
		}

		if (filter.Predicate != null)
		{
			WrappedServiceSubscriptionFilterPredicateDirectorJava director
				=new WrappedServiceSubscriptionFilterPredicateDirectorJava(filter.Predicate);
			int id= RRObjectHeap.addObject(director);
			filter2.setRRPredicateDirector(director,id);
		}

	}

	return filter2;
  }

  /**
   * Subscribes to available services by type and connects to them automatically.
   *
   * <p>Same as {@link #subscribeServiceByType(String[], ServiceSubscriptionFilter)} with no
   * filter.</p>
   *
   * @param service_types the service types to listen for, for example
   *     {@code com.robotraconteur.robotics.robot.Robot}
   * @return the active subscription
   */
  public ServiceSubscription subscribeServiceByType(String[] service_types)
  {
	return subscribeServiceByType(service_types, null);
  }

  /**
   * Subscribes to available services by type and connects to them automatically.
   *
   * <p>A {@link ServiceSubscription} tracks the availability of service types and creates
   * connections when services become available.</p>
   *
   * @param service_types the service types to listen for, for example
   *     {@code com.robotraconteur.robotics.robot.Robot}
   * @param filter a filter to select individual services based on specified criteria, or
   *     {@code null}
   * @return the active subscription
   */
  public ServiceSubscription subscribeServiceByType(String[] service_types, ServiceSubscriptionFilter filter)
  {

	WrappedServiceSubscriptionFilter filter2=subscribeService_LoadFilter(filter);

	vectorstring service_types2 = new vectorstring();
	for(int i=0; i<service_types.length; i++)
	{
		service_types2.add(service_types[i]);
	}

	WrappedServiceSubscription sub1=RobotRaconteurJava.wrappedSubscribeServiceByType(this, service_types2, filter2);
	return new ServiceSubscription(sub1);

  }

  /**
   * Subscribes to listen for available service information.
   *
   * <p>Same as {@link #subscribeServiceInfo2(String[], ServiceSubscriptionFilter)} with no
   * filter.</p>
   *
   * @param service_types the service types to listen for, for example
   *     {@code com.robotraconteur.robotics.robot.Robot}
   * @return the active subscription
   */
  public ServiceInfo2Subscription subscribeServiceInfo2(String[] service_types)
  {
	return subscribeServiceInfo2(service_types, null);
  }

  /**
   * Subscribes to listen for available service information.
   *
   * <p>A {@link ServiceInfo2Subscription} tracks the availability of service types and reports when
   * services become available or are lost. If connections to the available services are also
   * required, use {@link #subscribeServiceByType(String[], ServiceSubscriptionFilter)}
   * instead.</p>
   *
   * @param service_types the service types to listen for, for example
   *     {@code com.robotraconteur.robotics.robot.Robot}
   * @param filter a filter to select individual services based on specified criteria, or
   *     {@code null}
   * @return the active subscription
   */
  public ServiceInfo2Subscription subscribeServiceInfo2(String[] service_types, ServiceSubscriptionFilter filter)
  {

	WrappedServiceSubscriptionFilter filter2=subscribeService_LoadFilter(filter);

	vectorstring service_types2 = new vectorstring();
	for(int i=0; i<service_types.length; i++)
	{
		service_types2.add(service_types[i]);
	}

	WrappedServiceInfo2Subscription sub1=RobotRaconteurJava.wrappedSubscribeServiceInfo2(this, service_types2, filter2);
	return new ServiceInfo2Subscription(sub1);

  }

  /**
   * Subscribes to a service using a URL. Used to create robust connections to services.
   *
   * <p>Same as {@link #subscribeService(String[], String, Map, String)} with a single URL and no
   * authentication or object type.</p>
   *
   * @param url the connection URL
   * @return the active subscription
   */
  public ServiceSubscription subscribeService(String url)
  {
	  return subscribeService(url, null, null, null);
  }

  /**
   * Subscribes to a service using a URL. Used to create robust connections to services.
   *
   * <p>Same as {@link #subscribeService(String[], String, Map, String)} with a single URL and no
   * object type.</p>
   *
   * @param url the connection URL
   * @param username optional username for authentication, or {@code null}
   * @param credentials optional credentials for authentication, or {@code null}. Credentials
   *     often contain a {@code "password"} or token entry.
   * @return the active subscription
   */
  public ServiceSubscription subscribeService(String url, String username, Map<String,Object> credentials)
  {
	  return subscribeService(url, username, credentials, null);
  }


  /**
   * Subscribes to a service using a URL. Used to create robust connections to services.
   *
   * <p>Same as {@link #subscribeService(String[], String, Map, String)} with a single URL.</p>
   *
   * @param url the connection URL
   * @param username optional username for authentication, or {@code null}
   * @param credentials optional credentials for authentication, or {@code null}. Credentials
   *     often contain a {@code "password"} or token entry.
   * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
   *     recommended.
   * @return the active subscription
   */
  public ServiceSubscription subscribeService(String url, String username, Map<String, Object> credentials, String objecttype)
	{
		return subscribeService(new String[] {url}, username, credentials, objecttype);
	}

  /**
   * Subscribes to a service using one or more URLs. Used to create robust connections to services.
   *
   * <p>Same as {@link #subscribeService(String[], String, Map, String)} with no authentication or
   * object type.</p>
   *
   * @param url one or more candidate connection URLs
   * @return the active subscription
   */
  public ServiceSubscription subscribeService(String[] url)
  {
	  return subscribeService(url, null, null, null);
  }

  /**
   * Subscribes to a service using one or more URLs. Used to create robust connections to services.
   *
   * <p>Same as {@link #subscribeService(String[], String, Map, String)} with no object type.</p>
   *
   * @param url one or more candidate connection URLs
   * @param username optional username for authentication, or {@code null}
   * @param credentials optional credentials for authentication, or {@code null}. Credentials
   *     often contain a {@code "password"} or token entry.
   * @return the active subscription
   */
  public ServiceSubscription subscribeService(String[] url, String username, Map<String,Object> credentials)
  {
	  return subscribeService(url, username, credentials, null);
  }

	/**
	 * Subscribes to a service using one or more URLs. Used to create robust connections to services.
	 *
	 * <p>Creates a {@link ServiceSubscription} assigned to a service with one or more candidate
	 * connection URLs. The subscription attempts to maintain a persistent connection, reconnecting if
	 * the connection is lost.</p>
	 *
	 * @param url one or more candidate connection URLs
	 * @param username optional username for authentication, or {@code null}
	 * @param credentials optional credentials for authentication, or {@code null}. Credentials
	 *     often contain a {@code "password"} or token entry.
	 * @param objecttype the desired root object proxy type, or {@code null}. Optional but highly
	 *     recommended.
	 * @return the active subscription
	 */
	public final ServiceSubscription subscribeService(String[] url, String username, Map<String, Object> credentials, String objecttype)
	{
		MessageElementData credentials2 = null;
		try
		{
			if (username == null)
			{
				username = "";
			}
			if (credentials != null)
			{
				credentials2 = (MessageElementData)packVarType(credentials);
			}

			if (objecttype==null) objecttype="";

			vectorstring url1=new vectorstring();
			for (int i=0; i<url.length; i++)
			{
				url1.add(url[i]);
			}
			WrappedServiceSubscription sub1 = RobotRaconteurJava.wrappedSubscribeService(this, url1, username, credentials2, objecttype);
			return new ServiceSubscription(sub1);
		}
		finally
		{
			if (credentials2!=null) credentials2.delete();
		}

	}
  //End code typemap


%}

%include "RobotRaconteurNode.i"
