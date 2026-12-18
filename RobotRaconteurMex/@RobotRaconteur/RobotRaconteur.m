classdef RobotRaconteur
    % Robot Raconteur: A communication framework for robotics, automation, and IoT
    %
    %   <a href="http://robotraconteur.com">Robot Raconteur Website</a>
    %   <a href="https://github.com/robotraconteur/robotraconteur">Robot Raconteur GitHub</a>
    %   <a href="https://www.mathworks.com/matlabcentral/fileexchange/176028-robot-raconteur-matlab">Robot Raconteur Matlab Toolbox</a>
    %
    %   Installation
    %
    %   The Robot Raconteur Matlab Toolbox contains the MATLAB implementation
    %   of the Robot Raconteur framework. The toolbox can be installed
    %   using the Add-On manager, by downloading from the MATLAB file
    %   exchange, or by downloading from the Robot Raconteur GitHub
    %   Releases page. The preferred method to install is using the
    %   integrated Add-Ons manager. Click Add-Ons -> Search for
    %   "Robot Raconteur" -> select "Robot Raconteur Matlab" ->
    %   click "Add from Github". Robot Raconteur will be automatically
    %   installed and added to the MATLAB path.
    %
    %   Introduction
    %
    %   See the following files for introductory material for Robot
    %   Raconteur Matlab:
    %
    %   <a href="matlab:help RobotRaconteurFramework">RobotRaconteurFramework</a>
    %   <a href="https://github.com/robotraconteur/RobotRaconteur_MATLAB_Examples">Robot Raconteur Matlab Examples</a>
    %   <a href="matlab:help RobotRaconteurValueTypes">RobotRaconteurValueTypes</a>
    %   <a href="matlab:help RobotRaconteurObject">RobotRaconteurObject</a>
    %
    %   Global Functions
    %
    %   Robot Raconteur contains a number of global functions to interact
    %   with the local node. The most commonly used functions are:
    %
    %   <a href="matlab:help RobotRaconteur.ConnectService">RobotRaconteur.ConnectService</a> - Create a client connection to a service
    %   <a href="matlab:help RobotRaconteur.DisconnectService">RobotRaconteur.DisconnectService</a> - Close a client connection
    %   <a href="matlab:help RobotRaconteur.EnableEvents">RobotRaconteur.EnableEvents</a> - Enable events on a client object
    %   <a href="matlab:help RobotRaconteur.DisableEvents">RobotRaconteur.DisableEvents</a> - Disable events on a client object
    %   <a href="matlab:help RobotRaconteur.FindServiceByType">RobotRaconteur.FindServiceByType</a> - Find a service by type using discovery
    %   <a href="matlab:help RobotRaconteur.FindNodeByID">RobotRaconteur.FindNodeByID</a> - Find a node by NodeID using discovery
    %   <a href="matlab:help RobotRaconteur.FindNodeByName">RobotRaconteur.FindNodeByName</a> - Find a node by NodeName using discovery
    %   <a href="matlab:help RobotRaconteur.ProcessRequests">RobotRaconteur.ProcessRequests</a> - Process asynchronous ops such as events, callbacks, and async handlers
    %   <a href="matlab:help RobotRaconteur.RequestObjectLock">RobotRaconteur.RequestObjectLock</a> - Lock a client object
    %   <a href="matlab:help RobotRaconteur.ReleaseObjectLock">RobotRaconteur.ReleaseObjectLock</a> - Release a client object lock
    %   <a href="matlab:help RobotRaconteur.MonitorEnter">RobotRaconteur.MonitorEnter</a> - Create a monitor lock
    %   <a href="matlab:help RobotRaconteur.MonitorExit">RobotRaconteur.MonitorExit</a> - Release a monitor lock
    %   <a href="matlab:help RobotRaconteur.SubscribeServiceInfo2">RobotRaconteur.SubscribeServiceInfo2</a> - Create a ServiceInfo2Subscription
    %   <a href="matlab:help RobotRaconteur.SubscribeService">RobotRaconteur.SubscribeService</a> - Create a ServiceSubscription using a URL
    %   <a href="matlab:help RobotRaconteur.SubscribeServiceByType">RobotRaconteur.SubscribeServiceByType</a> - Create a ServiceSubscription to all services of a specified type
    %   <a href="matlab:help RobotRaconteur.SetLogLevel">RobotRaconteur.SetLogLevel</a> - Set the log level for Robot Raconteur
    %   <a href="matlab:help RobotRaconteur.OpenLogFile">RobotRaconteur.OpenLogFile</a> - Save log messages from Robot Raconteur to a file
    %
    %   An example of driving the Create robot from the tutorial:
    %
    %     o=RobotRaconteur.ConnectService('rr+tcp://localhost:52222/?service=Create');
    %     o.Drive(int16(100),int16(5000));
    %     pause(1);
    %     o.Drive(int16(0),int16(0));
    %
    %   See also RobotRaconteurFramework, RobotRaconteurAsyncOps,
    %     RobotRaconteurValueTypes, RobotRaconteurObject,
    %     RobotRaconteurGenerator, RobotRaconteurPipeEndpoint,
    %     RobotRaconteurWireConnection, RobotRaconteurMemoryClient,
    %     RobotRaconteurServiceInfo2Subscription,
    %     RobotRaconteurServiceSubscription, RobotRaconteurPipeSubscription,
    %     RobotRaconteurWireSubscription

    methods
        function a=RobotRaconteur(c)
           valid_commands = {'ConnectService', 'DisconnectService', ...
               'EnableEvents', 'DisableEvents', 'FindServiceByType', ...
               'FindNodeByID', 'FindNodeByName', 'UpdateDetectedNodes', ...
               'GetDetectedNodes', 'ProcessRequests', 'RequestObjectLock', ...
               'ReleaseObjectLock', 'MonitorEnter', 'MonitorExit', ...
               'GetPulledServiceTypes', 'GetPulledServiceType', ...
               'nowUTC', 'Sleep', 'CreateRate', ...
               'SubscribeServiceByType', 'SubscribeServiceInfo2', ...
               'SubscribeService', 'GetServiceType', ...
               'GetRegisteredServiceTypes', 'RegisterServiceType', ...
               'JsonEncodeValue', 'JsonDecodeValue', 'JsonEncodeDocument', ...
               'JsonDecodeDocument', ...
               'StartLocalClient', 'StartLocalServer', 'StartTcpServer', ...
               'StartTcpServerPortSharer', 'GetTcpListenPort', ...
               'IsTcpPortSharerRunning', 'LoadTlsNodeCertificate', ...
               'IsTlsNodeCertificateLoaded', 'RegisterServer', ...
               'CloseService', 'ProcessServerRequests', 'Shutdown', ...
               'getRequestTimeout', 'setRequestTimeout', ...
               'getTransportTimeout', 'setTransportTimeout', ...
               'GetLogLevel', 'SetLogLevel', 'OpenLogFile', ...
               'CloseLogFile'};
           valid_commands2 = join(valid_commands, ', ');
           error(strcat('Valid commands are ', valid_commands2{1}));
        end
    end

    methods(Static=true)

        function ret=Connect(url,username,credentials)
        % RobotRaconteur.Connect Deprecated, use RobotRaconteur.ConnectService
			if(nargin ==1)
				ret=RobotRaconteurMex('Connect',url);
			else
				ret=RobotRaconteurMex('Connect',url,username,credentials);
		    end
        end

		function obj=ConnectService(url,username,credentials)
        % RobotRaconteur.ConnectService Connect to a Robot Raconteur service.
        %    obj = RobotRaconteur.ConnectService(url) Connect to a service
        %    at url.
        %
        %    obj = RobotRaconteur.ConnectService(url,username,credentials)
        %    Connect to a service at url with authentication.
        %
        %    Robot Raconteur connects to services using urls. These URLs
        %    specify the transport type to use, the connection information
        %    for the transport to connect to the remote node, optional node
        %    information including NodeID and/or NodeName, and the name of
        %    the service. Example URLs:
        %
        %        rr+tcp://localhost:2354/?service=Create
        %        rr+tcp://localhost:2355/?service=Webcam
        %
        %    url may also be a cell array of URLs, or a string with URLs
        %    separated by commas. All the URLs are tried, and the first
        %    successful connection is used. The ConnectionURL field
        %    returned by RobotRaconteur.FindServiceByType can be passed
        %    directly.
        %
        %    See <a href="matlab:help RobotRaconteurFramework">RobotRaconteurFramework</a> for more information on URLs
        %
        %    If the connection is successful, an object reference
        %    (sometimes called a proxy) is returned. This proxy can be used
        %    to communicate with the service. See <a href="matlab:help RobotRaconteurObject">RobotRaconteurObject</a>
        %    for more information on using the service.
        %
        %    Clients may also pass a username and credentials when
        %    connecting to authenticate with the service. The username is a
        %    string, while credentials is a containers.Map with string
        %    keys and RobotRaconteurVarValue values. See the examples
        %    below for an authenticated connect example.
        %
        %    Client connections will be closed when MATLAB exits, or can be
        %    disconnected using RobotRaconteur.DisconnectService
        %
        %    Examples:
        %
        %       % Connect to a service without authentication
        %       url = 'rr+tcp://localhost:2355?service=Webcam'
        %       c = RobotRaconteur.ConnectService(url)
        %
        %       % Do something with c
        %       RobotRaconteur.DisconnectService(c)
        %
        %
        %       % Connect and authenticate with password
        %       url = 'rr+tcp://localhost:2355?service=Webcam'
        %       username = 'my_username'
        %       credentials = containers.Map({'password'}, ...
        %           {RobotRaconteurVarValue('my_password','string')})
        %       c = RobotRaconteur.ConnectService(url, username, credentials)
        %
        %    See also RobotRaconteur.DisconnectService

			if nargin ==1
				obj=RobotRaconteurMex('Connect',url);
			else
				obj=RobotRaconteurMex('Connect',url,username,credentials);
		    end
        end

        function Disconnect(objref)
        % RobotRaconteur.Disconnect Deprecated, use RobotRaconteur.DisconnectService
           disconnect(objref);
        end

		function DisconnectService(objref)
        % RobotRaconteur.DisconnectService Disconnect a Robot Raconteur
        % service.
        %    RobotRaconteur.DisconnectService(obj) Disconnect a previously
        %    connected service.
        %
        %    Example:
        %
        %       url = 'rr+tcp://localhost:2355?service=Webcam'
        %       c = RobotRaconteur.ConnectService(url)
        %
        %       % Do something with c
        %       RobotRaconteur.DisconnectService(c)
        %
        %    See also RobotRaconteur.ConnectService

           disconnect(objref);
        end

        function EnableEvents(obj)
        % RobotRaconteur.EnableEvents Enable events for a Robot Raconteur
        % client object
        %    RobotRaconteur.EnableEvents(obj) Enable events for obj
        %
        %    By default, MATLAB will ignore events received from services.
        %    Use RobotRaconteur.EnableEvents to enable receiving events.
        %
        %    Use RobotRaconteurObject/addlistener to add an event listener
        %    and RobotRaconteur.ProcessRequests to process received events.
        %
        %    Example:
        %
        %       url = 'rr+tcp://localhost:2355?service=Webcam'
        %       c = RobotRaconteur.ConnectService(url)
        %
        %       % Enable receiving events
        %       RobotRaconteur.EnableEvents(c)
        %
        %       function Bump()
        %           disp('Bump!')
        %       end
        %
        %       % Add a listener
        %       addlistener(c,'Bump',@Bump)
        %
        %       % Process events
        %       disp('Waiting for events/callbacks')
        %       for i=1:100
        %           %Process any pending events or callbacks
        %           RobotRaconteur.ProcessRequests();
        %           pause(.1);
        %       end
        %
        %   See also RobotRaconteur.ConnectService
        %   RobotRaconteur.DisableEvents RobotRaconteurObject/addlistener
        %   RobotRaconteur.ProcessRequests

           enableevents(obj);
        end

        function DisableEvents(obj)
        % RobotRaconteur.DisableEvents Disable events for a Robot Raconteur
        % client object
        %     RobotRaconteur.DisableEvents(obj) Disable events for obj
        %
        %     Disable events for an object previously enabled using
        %     RobotRaconteur.EnableEvents
        %
        %     See RobotRaconteur.EnableEvents for examples
        %
        % See also RobotRaconteur.EnableEvents
        % RobotRaconteur.ProcessRequests

           disableevents(obj);
        end

        function s=FindService(name)
        % RobotRaconteur.FindService Deprecated, use RobotRaconteur.FindServiceByType
           s=RobotRaconteurMex('FindService',name);
        end

		function s=FindServiceByType(typename)
        % RobotRaconteur.FindServiceByType Use discovery to find
        % services by the type of the root object
        %     services = RobotRaconteur.FindServiceByType(typename) Find a
        %     service with a root object that is typename or implements
        %     typename.
        %
        %     Robot Raconteur provides discovery to automatically find
        %     services on the local network. The FindServiceByType function
        %     uses discovery to find services that have a root object that
        %     is typename or implements typename. typename is a type
        %     defined in a service definition file. For example, the
        %     webcam service root object has the Robot Raconteur type
        %     'experimental.createwebcam2.WebcamHost'.
        %
        %     services is a cell array containing the detected services.
        %     Each service contains the fields Name, RootObjectType,
        %     RootObjectImplements, ConnectionURL, Attributes, NodeID, and
        %     NodeName. This metadata can be used to determine which
        %     service should be connected. Pass the contents of
        %     ConnectionURL to ConnectService to create a connection.
        %
        %     Example:
        %
        %       % If the MATLAB toolbox was just loaded, update the detected
        %       % nodes
        %       RobotRaconteur.UpdateDetectedNodes();
        %
        %       % Find the available webcams
        %       services = RobotRaconteur.FindServiceByType( ...
        %           'experimental.createwebcam2.WebcamHost');
        %
        %       % Make sure a service was detected
        %       assert(length(services) > 0, 'No services detected')
        %
        %       % Connect to the first detected service
        %       c = RobotRaconteur.ConnectService(services{1}.ConnectionURL);
        %
        %       % c is now ready for use
        %
        %       % When done, disconnect service
        %       RobotRaconteur.DisconnectService(c);
        %
        %   See also RobotRaconteur.ConnectService
        %   RobotRaconteur.FindNodeByID RobotRaconteur.FindNodeByName

           s=RobotRaconteurMex('FindService',typename);
        end

		function s=FindNodeByID(nodeid)
        % RobotRaconteur.FindNodeByID Use discovery to find a
        % node with a specified NodeID
        %     nodes = RobotRaconteur.FindNodeByID(nodeid) Find nodes with nodeid
        %
        %     Note: This function is rarely used. If you are not sure why
        %     you need this function, you do not need it.
        %
        %     Robot Raconteur nodes have a NodeID and a NodeName. The
        %     NodeID is a unique 128-bit UUID. The NodeName is a human
        %     readable name that may not be unique. Use
        %     RobotRaconteur.FindNodeByID to find nodes on the local
        %     network that have a specific NodeID.
        %
        %     nodes is a cell array containing the detected nodes. Each
        %     node contains the fields NodeID, NodeName, and ConnectionURL
        %
        %     Example:
        %
        %       % If the MATLAB toolbox was just loaded, update the detected
        %       % nodes
        %       RobotRaconteur.UpdateDetectedNodes();
        %
        %       % Find the available nodes
        %       nodes = RobotRaconteur.FindNodeByID( ...
        %           'e1d5d1a9-906d-4d3c-95cb-e035fce95464');
        %
        %    See also RobotRaconteur.FindNodeByName
        %    RobotRaconteur.FindServiceByType

           s=RobotRaconteurMex('FindNodeByID',nodeid);
        end

		function s=FindNodeByName(name)
        % RobotRaconteur.FindNodeByName Use discovery to find a
        % node with a specified NodeName
        %     nodes = RobotRaconteur.FindNodeByName(name) Find nodes with name
        %
        %     Note: This function is rarely used. If you are not sure why
        %     you need this function, you do not need it.
        %
        %     Robot Raconteur nodes have a NodeID and a NodeName. The
        %     NodeID is a unique 128-bit UUID. The NodeName is a human
        %     readable name that may not be unique. Use
        %     RobotRaconteur.FindNodeByName to find nodes on the local
        %     network that have a specific NodeName.
        %
        %     nodes is a cell array containing the detected nodes. Each
        %     node contains the fields NodeID, NodeName, and ConnectionURL
        %
        %     Example:
        %
        %       % If the MATLAB toolbox was just loaded, update the detected
        %       % nodes
        %       RobotRaconteur.UpdateDetectedNodes();
        %
        %       % Find the available nodes
        %       nodes = RobotRaconteur.FindNodeByName( ...
        %           'experimental.createwebcam2');
        %
        %     See also RobotRaconteur.FindNodeByID
        %     RobotRaconteur.FindServiceByType
           s=RobotRaconteurMex('FindNodeByName',name);
        end

		function UpdateDetectedNodes()
        % RobotRaconteur.UpdateDetectedNodes Update the detected node
        % cache
        %
        %   When Robot Raconteur Matlab first starts up, it has not had
        %   time to detect nodes. Call
        %   RobotRaconteur.UpdateDetectedNodes(), or wait 10 seconds before
        %   performing discovery operations. If a node on the local network
        %   is not being detected, call
        %   RobotRaconteur.UpdateDetectedNodes() to refresh the local
        %   cache.
        %
        %   Example:
        %
        %       RobotRaconteur.UpdateDetectedNodes()
        %       nodes = RobotRaconteur.GetDetectedNodes()
        %
        %   See also RobotRaconteur.FindServiceByType
        %   RobotRaconteur.FindNodeByID RobotRaconteur.FindNodeByName
        %   RobotRaconteur.GetDetectedNodes
			RobotRaconteurMex('UpdateDetectedNodes');
		end

		function s=GetDetectedNodes()
        % RobotRaconteur.GetDetectedNodes Get the NodeIDs of the nodes
        % currently in the detected nodes cache
        %    nodes = RobotRaconteur.GetDetectedNodes() Get the detected
        %    nodes
        %
        %    Robot Raconteur maintains a cache of the nodes detected on the
        %    local network. When a discovery or subscription request
        %    occurs, the nodes are interrogated to find what services are
        %    available. RobotRaconteur.GetDetectedNodes() returns the
        %    NodeID of the nodes currently in the detected nodes cache. Use
        %    RobotRaconteur.FindNodeByID to return more information about a
        %    specific node.
        %
        %    Example:
        %
        %       RobotRaconteur.UpdateDetectedNodes();
        %
        %       % Get the detected nodes
        %       nodes = RobotRaconteur.GetDetectedNodes();
        %
        %       assert(length(nodes) > 0)
        %
        %       % Get information about a specific node
        %       node_info = RobotRaconteur.FindNodeByID(nodes{1});
        %
        %    See also RobotRaconteur.UpdateDetectedNodes
        %    RobotRaconteur.FindNodeByID

			s=RobotRaconteurMex('GetDetectedNodes');
		end

        function ProcessRequests()
        % RobotRaconteur.ProcessRequests Process events, callbacks, and
        % asynchronous handlers
        %
        %    MATLAB is a single threaded environment. This means that
        %    events coming from the service, callback requests, and
        %    asynchronous operations, cannot be handled in the background.
        %    MATLAB must use the main thread to process what would normally
        %    be background operations. (See "Cooperative Multitasking" for
        %    more information.) For Robot Raconteur clients, call
        %    RobotRaconteur.ProcessRequests repeatedly to process these
        %    background operations, if they are being used.
        %
        %    See RobotRaconteur.EnableEvents for an example of using
        %    RobotRaconteur.ProcessRequests
        %
        %    See also RobotRaconteur.EnableEvents
        %    RobotRaconteurObject/addlistener

           RobotRaconteurMex('ProcessRequests');
        end

        function RequestObjectLock(obj,type)
        % RobotRaconteur.RequestObjectLock Request an exclusive access
        % lock to a service object.
        %   RobotRaconteur.RequestObjectLock(obj,type) Called by clients to
        %   request an exclusive lock on a service object and all
        %   subobjects (objrefs) in the service. The exclusive
        %   access lock will prevent other users ("User" lock) or client
        %   connections ("Client" lock) from interacting with objects.
        %
        %   obj must be an object returned by RobotRaconteur.ConnectService
        %   or an objref. type must be either 'User' or 'Client'. If type is
        %   omitted, a 'User' lock is created.
        %
        %   Example:
        %
        %       url = 'rr+tcp://localhost:2354/?service=Create'
        %       c = RobotRaconteur.ConnectService(url)
        %
        %       % Request exclusive access to the robot from this client
        %       % connection
        %       RobotRaconteur.RequestObjectLock(c, 'Client')
        %
        %       % Interact with the robot
        %       c.Drive(int16(100),int16(5000));
        %
        %       % Release the exclusive object lock
        %       RobotRaconteur.ReleaseObjectLock(c)
        %
        %   See also RobotRaconteur.ReleaseObjectLock
        %   RobotRaconteur.ConnectService

            if (nargin==1)
                type='User';
            end
            if (strcmp(type,'User'))
                lockop(obj,'RequestUserLock');
            elseif (strcmp(type,'Client'))
                lockop(obj,'RequestClientLock');
            else
                error('Unknown command')
            end
        end

        function ReleaseObjectLock(obj)
        % RobotRaconteur.ReleaseObjectLock Release a lock previously
        % created with RobotRaconteur.RequestObjectLock
        %   RobotRaconteur.ReleaseObjectLock(obj)
        %
        %   Releases a previously created exclusive access lock. Locks are
        %   also released when client connections are closed, or when
        %   MATLAB is closed.
        %
        %   obj must be an object reference previously locked with
        %   RobotRaconteur.RequestObjectLock
        %
        %   See RobotRaconteur.RequestObjectLock for an example
        %
        %   See also RobotRaconteur.RequestObjectLock
        %   RobotRaconteur.ConnectService

            lockop(obj,'ReleaseUserLock');
        end

        function MonitorEnter(obj)
        % RobotRaconteur.MonitorEnter Creates a monitor lock on a
        % specified object.
        %   RobotRaconteur.MonitorEnter(obj) Monitor locks are
        %   intended for short operations that require
        %   guarding to prevent races, corruption, or other concurrency
        %   problems. Monitors emulate a single thread locking the service
        %   object.
        %
        %   obj must be an object returned by RobotRaconteur.ConnectService
        %   or an objref.
        %
        %   Example:
        %
        %       url = 'rr+tcp://localhost:2354/?service=Create'
        %       c = RobotRaconteur.ConnectService(url)
        %
        %       % Request a monitor lock
        %       RobotRaconteur.MonitorEnter(c)
        %
        %       % Read a potentially volatile value
        %       a = c.DistanceTraveled
        %
        %       % Release the monitor lock
        %       RobotRaconteur.MonitorExit(c)
        %
        %   See also RobotRaconteur.MonitorExit
        %   RobotRaconteur.ConnectService

           lockop(obj,'MonitorEnter');
        end

        function MonitorExit(obj)
        % RobotRaconteur.MonitorExit Release a monitor lock
        % created with RobotRaconteur.MonitorEnter
        %   RobotRaconteur.MonitorExit(obj)  Releases a previously created
        %   monitor lock. Locks are also released when client connections
        %   are closed, or when MATLAB is closed.
        %
        %   obj must be an object reference previously locked with
        %   RobotRaconteur.MonitorEnter
        %
        %   See RobotRaconteur.MonitorEnter for an example
        %
        %   See also RobotRaconteur.MonitorEnter
        %   RobotRaconteur.ConnectService
            lockop(obj,'MonitorExit');
        end

        function types=GetPulledServiceTypes(obj)
        % RobotRaconteur.GetPulledServiceTypes Get the names of
        % the service definitions pulled by the client
        %    types = RobotRaconteur.GetPulledServiceTypes(obj)
        %
        %    Robot Raconteur uses service definitions, also referred to as
        %    "service types", to define the data and object types used by a
        %    service. MATLAB clients "pull" these service definitions while
        %    forming a connection to the service. These service types are
        %    then used to enable "plug-and-play" operation. The
        %    RobotRaconteur.GetPulledServiceTypes function returns a cell
        %    array of strings containing the names of these pulled robdef
        %    types.
        %
        %    Example:
        %
        %       url = 'rr+tcp://localhost:2354/?service=Create'
        %       c = RobotRaconteur.ConnectService(url);
        %
        %       % Get the names of the pulled service types
        %       pulled_types = RobotRaconteur.GetPulledServiceTypes(c);
        %
        %       % For this service will print {'experimental.create2'}
        %       disp(pulled_types);
        %
        %       % Get and print the full text of the first pulled type
        %       robdef_text = RobotRaconteur.GetPulledServiceType(c,pulled_types{1});
        %       disp(robdef_text);
        %
        %   See also RobotRaconteur.GetPulledServiceType
        %   RobotRaconteur.ConnectService

           types=getpulledservicetypes(obj);
        end

        function robdef_text=GetPulledServiceType(obj,name)
        % RobotRaconteur.GetPulledServiceType Get a service definition pulled by
        % the client
        %    robdef_text = RobotRaconteur.GetPulledServiceType(obj, name) returns
        %    the full text of the service definition name that was pulled by the
        %    client obj.
        %
        %    Robot Raconteur uses service definitions, also referred to as "service
        %    types", to define the data and object types used by a service. MATLAB
        %    clients "pull" these service definitions while forming a connection to
        %    the service. These service types are then used to enable
        %    "plug-and-play" operation. Use RobotRaconteur.GetPulledServiceTypes to
        %    get the names of the pulled service definitions.
        %
        %    Example:
        %
        %       url = 'rr+tcp://localhost:2354/?service=Create'
        %       c = RobotRaconteur.ConnectService(url);
        %
        %       % Get and print the full text of the first pulled type
        %       robdef_text = ...
        %           RobotRaconteur.GetPulledServiceType(c,'experimental.create2');
        %       disp(robdef_text);
        %
        %   See also RobotRaconteur.GetPulledServiceTypes
        %   RobotRaconteur.ConnectService

           robdef_text=getpulledservicetype(obj,name);
        end

        function empty_structure=CreateStructure(obj,structure_type)
        % RobotRaconteur.CreateStructure Create a structure with fields set to
        % default values
        %    s = RobotRaconteur.CreateStructure(obj, structure_type) creates a new
        %    structure of type structure_type, with all fields set to default
        %    values. obj is a client object returned by
        %    RobotRaconteur.ConnectService. structure_type is the fully qualified
        %    name of the structure, and must be defined in a service definition
        %    pulled by the client.
        %
        %    Using CreateStructure is not required, but it helps avoid errors from
        %    missing fields or fields with the wrong type.
        %
        %    Example:
        %
        %       s = RobotRaconteur.CreateStructure(c, 'experimental.value_types.MyStructure');
        %       s.a = 5;
        %       c.k_struct = s;
        %
        %    See also RobotRaconteur.ConnectService RobotRaconteurValueTypes


            empty_structure=createstructure(obj,structure_type);
        end

        function consts=GetConstants(obj,service_type)
        % RobotRaconteur.GetConstants Get the constants and enums defined in a
        % service definition
        %    consts = RobotRaconteur.GetConstants(obj, service_type) returns a
        %    structure containing the constants and enums defined in the service
        %    definition service_type. obj is a client object returned by
        %    RobotRaconteur.ConnectService. service_type is the name of a service
        %    definition pulled by the client, for example
        %    'com.robotraconteur.robotics.robot'.
        %
        %    Constants and enums defined at the service definition level are fields
        %    of the returned structure. Constants defined inside an object or
        %    structure type are in a nested structure named after the type. Each
        %    enum is a structure with a field for each enum value, as an int32.
        %
        %    Example:
        %
        %       c = RobotRaconteur.ConnectService(url);
        %       robot_const = RobotRaconteur.GetConstants(c, 'com.robotraconteur.robotics.robot');
        %       halt_mode = robot_const.RobotCommandMode.halt;
        %
        %    See also RobotRaconteur.GetPulledServiceTypes

            consts=constants(obj,service_type);
        end

		function t=nowUTC()
        % RobotRaconteur.nowUTC The current time in UTC time zone.
        %   t = RobotRaconteur.nowUTC Uses the internal node clock to get
        %   the current time in UTC, returned as a MATLAB serial date
        %   number. While this will normally use the system clock, this
        %   may use simulation time in certain circumstances.
        %
        %   Example:
        %
        %       t = RobotRaconteur.nowUTC();
        %       disp(t);
        %
			ts=RobotRaconteurMex('NowUTC');
            % cSpell: disable-next-line
			t=datenum(datevec(ts,'yyyymmddTHHMMSS.FFF'));
		end

		function t=clockUTC()
        % RobotRaconteur.clockUTC Deprecated, use RobotRaconteur.nowUTC
			ts=RobotRaconteurMex('NowUTC');
            % cSpell: disable-next-line
			t=datevec(ts,'yyyymmddTHHMMSS.FFF');
		end

		function t=NowNodeTime()
        % RobotRaconteur.NowNodeTime The current node time
        %   t = RobotRaconteur.NowNodeTime() returns the current node time as a
        %   MATLAB serial date number.
        %
        %   UTC time is not monotonic, due to leap seconds and the possibility of
        %   the system clock being changed by the user. The "node time" used by
        %   Robot Raconteur is synchronized to UTC when the node starts, and then
        %   increases steadily from that time. It ignores later changes to the
        %   system clock and leap second corrections.
        %
        %   Example:
        %
        %       t = RobotRaconteur.NowNodeTime();
        %       disp(datestr(t, 'yyyy-mm-dd HH:MM:SS.FFF'));
        %
        %   See also RobotRaconteur.NodeSyncTimeUTC RobotRaconteur.nowUTC

			ts=RobotRaconteurMex('NowNodeTime');
            % cSpell: disable-next-line
			t=datenum(datevec(ts,'yyyymmddTHHMMSS.FFF'));
		end

		function t=NodeSyncTimeUTC()
        % RobotRaconteur.NodeSyncTimeUTC The time the node clock was synchronized
        %   t = RobotRaconteur.NodeSyncTimeUTC() returns the UTC time when the node
        %   synchronized its clock with the system clock, as a MATLAB serial date
        %   number.
        %
        %   The node synchronizes its clock with the system time in UTC when the
        %   node is initialized. After this time a steady clock is used, so the node
        %   clock does not jump forward or back when the system time changes.
        %
        %   See also RobotRaconteur.NowNodeTime RobotRaconteur.nowUTC

			ts=RobotRaconteurMex('NodeSyncTimeUTC');
            % cSpell: disable-next-line
			t=datenum(datevec(ts,'yyyymmddTHHMMSS.FFF'));
		end

		function Sleep(duration)
        % RobotRaconteur.Sleep Sleeps for a specified duration.
        %   RobotRaconteur.Sleep(duration) Normally will sleep based on
        %   the system clock, but in certain circumstances will
        %   use simulation time. duration is the length of time to sleep
        %   in seconds.
        %
        %   Only use this function if the node may be using simulation
        %   time. Use pause() otherwise.
        %
        %   Example:
        %
        %       % Sleep for 500 ms
        %       RobotRaconteur.Sleep(0.5)
        %
        %   See also pause RobotRaconteur.CreateRate

			RobotRaconteurMex('Sleep',double(duration));
		end

		function r=CreateRate(frequency)
        % RobotRaconteur.CreateRate Create a Rate with the specified
        % frequency
        %   r = RobotRaconteur.CreateRate(frequency) is used to create a
        %   Rate object that can be used to stabilize periodic loops with a
        %   specified frequency. The frequency will normally use the system
        %   clock, unless the node is using simulation time.
        %
        %   frequency is the Rate frequency in Hz
        %
        %   Example:
        %
        %       % Create the rate with a frequency of 10 Hz
        %       r = RobotRaconteur.CreateRate(10)
        %
        %       while true
        %           % Sleep on the rate to stabilize frequency
        %           r.Sleep()
        %
        %           % Do actions in the loop
        %           disp('loop!')
        %       end
        %
        %  See also RobotRaconteurRate RobotRaconteur.Sleep

			r=RobotRaconteurRate(frequency);
		end

		function subscription=SubscribeServiceByType(service_types,filter)
        % RobotRaconteur.SubscribeServiceByType Subscribe to listen for
        % available services and automatically connect.
        %   subscription = RobotRaconteur.SubscribeServiceByType(service_types,filter) A
        %   ServiceSubscription will track the availability of service
        %   types and create connections when available.
        %
        %   service_types is a string or a cell array of strings of the
        %   service types, for example 'experimental.create2.Create'.
        %
        %   filter is an optional struct. Fields that are not present
        %   match any value. The following fields are supported:
        %
        %       'ServiceNames':     A cell array of strings containing the
        %                           allowed service names
        %       'TransportSchemes': A cell array of strings containing
        %                           allowed transport schemes
        %       'Nodes':            A cell array of structs with the
        %                           optional fields NodeID, NodeName,
        %                           Username, and Credentials
        %       'Attributes':       A containers.Map of service attribute
        %                           names and the values to match
        %       'AttributesMatchOperator': 'and', 'or', 'nand', or 'nor'
        %       'MaxConnections':   The number of maximum connections allowed
        %
        %   The 'Predicate' filter field is not supported in MATLAB.
        %
        %   The returned ServiceSubscription object has a number of
        %   functions available, including accessing object, pipe
        %   subscriptions, and wire subscriptions. See
        %   <a href="matlab:help RobotRaconteurServiceSubscription">RobotRaconteurServiceSubscription</a>
        %   for more information.
        %
        %   Example:
        %
        %       %Subscribe to the service
        %       service_type = 'experimental.create2.Create'
        %       sub = RobotRaconteur.SubscribeServiceByType(service_type);
        %
        %       % Get the default client, waiting 5 seconds for the client
        %       % to be connected
        %       c = sub.GetDefaultClientWait(5);
        %
        %       % Client c is now available for use
        %       c.Drive(int16(100),int16(5000));
        %
        %       % Close subscription. This will also close all client
        %       % connections
        %
        %       sub.Close();
        %
        %   See also RobotRaconteur.SubscribeService
        %   RobotRaconteur.SubscribeServiceInfo2 RobotRaconteurServiceInfo2Subscription

            if(nargin ==1)
				subscription=RobotRaconteurMex('SubscribeServiceByType',service_types);
            else
				subscription=RobotRaconteurMex('SubscribeServiceByType',service_types,filter);
            end
        end

        function ret=SubscribeServiceInfo2(service_types,filter)
        % RobotRaconteur.SubscribeServiceInfo2 Subscribe to listen for
        % available services and return connection info and metadata.
        %   subscription = RobotRaconteur.SubscribeServiceInfo2(service_types,filter)
        %   A ServiceInfo2Subscription will track the availability of
        %   service types and provide connection information and metadata.
        %
        %   service_types is a string or a cell array of strings of the
        %   service types, for example 'experimental.create2.Create'.
        %
        %   filter is an optional struct. Fields that are not present
        %   match any value. The following fields are supported:
        %
        %       'ServiceNames':     A cell array of strings containing the
        %                           allowed service names
        %       'TransportSchemes': A cell array of strings containing
        %                           allowed transport schemes
        %       'Nodes':            A cell array of structs with the
        %                           optional fields NodeID, NodeName,
        %                           Username, and Credentials
        %       'Attributes':       A containers.Map of service attribute
        %                           names and the values to match
        %       'AttributesMatchOperator': 'and', 'or', 'nand', or 'nor'
        %       'MaxConnections':   The number of maximum connections allowed
        %
        %   The 'Predicate' filter field is not supported in MATLAB.
        %
        %   The returned ServiceInfo2Subscription object allows the user
        %   to retrieve the information about detected services.
        %
        %   Example:
        %
        %       %Subscribe to the service info
        %       service_type = 'experimental.create2.Create'
        %       sub = RobotRaconteur.SubscribeServiceInfo2(service_type);
        %
        %       % Wait a few seconds for discovery to take place
        %       pause(5)
        %
        %       % Print out information about the first detected service
        %       % GetDetectedServiceInfo2 returns a containers.Map. The
        %       % values have the same fields as the services returned by
        %       % RobotRaconteur.FindServiceByType
        %       service_infos = values(sub.GetDetectedServiceInfo2());
        %       disp(service_infos{1});
        %
        %       sub.Close();
        %
        %   See also RobotRaconteur.FindServiceByType
        %   RobotRaconteur.SubscribeService RobotRaconteurServiceInfo2Subscription

            if(nargin ==1)
				ret=RobotRaconteurMex('SubscribeServiceInfo2',service_types);
            else
				ret=RobotRaconteurMex('SubscribeServiceInfo2',service_types,filter);
            end
		end

		function subscription=SubscribeService(url,username,credentials)
        % RobotRaconteur.SubscribeService Subscribe to a service using one
        % or more URL. Used to create robust connections to services
        %    subscription = RobotRaconteur.SubscribeService(url,username,credentials) is
        %    used to create a subscription to a single service at a given
        %    URL. The subscription can be used to create a robust
        %    connection to a service, that will reconnect if the connection
        %    is lost. Wire and pipe subscriptions can be used to create
        %    robust connections to specific members. Use
        %    subscription.GetDefaultClient() or
        %    subscription.GetDefaultClientWait(t) to retrieve the client
        %    object for use. Do not save this object, since it may change if
        %    the subscription needs to create a new connection.
        %
        %    The arguments for RobotRaconteur.SubscribeService are the same
        %    as RobotRaconteur.ConnectService.
        %
        %    The returned ServiceSubscription object has a number of
        %    functions available, including accessing object, pipe
        %    subscriptions, and wire subscriptions. See
        %    <a href="matlab:help RobotRaconteurServiceSubscription">RobotRaconteurServiceSubscription</a> for more information.
        %
        %    Example:
        %
        %       %Subscribe to the service
        %       url = 'rr+tcp://localhost:2354/?service=Create'
        %       sub = RobotRaconteur.SubscribeService(url);
        %
        %       % Get the default client, waiting 5 seconds for the client
        %       % to be connected
        %       c = sub.GetDefaultClientWait(5);
        %
        %       % Client c is now available for use
        %       c.Drive(int16(100),int16(5000));
        %
        %       % Close subscription. This will also close all client
        %       % connections
        %
        %       sub.Close();
        %
        %    See also RobotRaconteur.ConnectService, RobotRaconteur.SubscribeServiceByType,
        %        RobotRaconteurServiceSubscription
        %

			if nargin ==1
				subscription=RobotRaconteurMex('SubscribeService',url);
			else
				subscription=RobotRaconteurMex('SubscribeService',url,username,credentials);
		    end
        end

		%Server Functions

		function n=GetServiceType(servicename)
        % RobotRaconteur.GetServiceType Get the text of a registered service
        % definition
        %   robdef_text = RobotRaconteur.GetServiceType(servicename) returns the
        %   service definition text of a service type previously registered with
        %   RobotRaconteur.RegisterServiceType. servicename is the name of the
        %   service definition, for example 'experimental.my_service'.
        %
        %   This function is only used when MATLAB acts as a service. Clients use
        %   RobotRaconteur.GetPulledServiceType instead.
        %
        %   See also RobotRaconteur.RegisterServiceType
        %   RobotRaconteur.GetRegisteredServiceTypes
        %   RobotRaconteur.GetPulledServiceType
			n=RobotRaconteurMex('GetServiceType',servicename);
		end

		function n=GetRegisteredServiceTypes()
        % RobotRaconteur.GetRegisteredServiceTypes Get the names of the registered
        % service types
        %   types = RobotRaconteur.GetRegisteredServiceTypes() returns the names of
        %   the service definitions registered with the node.
        %
        %   This function is only used when MATLAB acts as a service. Clients use
        %   RobotRaconteur.GetPulledServiceTypes instead.
        %
        %   See also RobotRaconteur.RegisterServiceType
        %   RobotRaconteur.GetServiceType RobotRaconteur.GetPulledServiceTypes
			n=RobotRaconteurMex('GetRegisteredServiceTypes');
		end

		function RegisterServiceType(typestring)
        % RobotRaconteur.RegisterServiceType Register a service definition
        %   RobotRaconteur.RegisterServiceType(robdef_text) registers a service
        %   definition with the node. robdef_text is the full text of the service
        %   definition, in the same format as a .robdef file.
        %
        %   This function is only used when MATLAB acts as a service. The service
        %   definition must be registered before RobotRaconteur.RegisterService is
        %   called with an object type from the definition. Clients do not need to
        %   register service definitions, because they are pulled from the service
        %   when the client connects.
        %
        %   The definition is checked together with the service definitions that are
        %   already registered. An error is thrown if the definition is not valid.
        %
        %   Example:
        %
        %       robdef_text = fileread('experimental.my_service.robdef');
        %       RobotRaconteur.RegisterServiceType(robdef_text);
        %
        %   See also RobotRaconteur.RegisterService
        %   RobotRaconteur.GetRegisteredServiceTypes RobotRaconteur.GetServiceType
			RobotRaconteurMex('RegisterServiceType',typestring);
		end

		function json=JsonEncodeValue(value,type,options)
        % RobotRaconteur.JsonEncodeValue Encode a value as JSON, without the
        % document root
        %   json = RobotRaconteur.JsonEncodeValue(value, type) encodes value as
        %   JSON. type is the Robot Raconteur type of the value as a type string,
        %   with named types fully qualified, for example 'double[]' or
        %   'experimental.my_service.MyStructure{list}'. The value is converted as
        %   it is for a property of that type. Use for values whose type is known
        %   to the reader.
        %
        %   json = RobotRaconteur.JsonEncodeValue(value, type, options) also sets
        %   the options. options is a struct with any of the fields:
        %
        %     client                         a client object reference. The
        %                                    service types it pulled are used
        %                                    to find named types
        %     indent                         -1 (default) for one line, 0 or more
        %                                    for one element per line, indented
        %                                    by that many spaces
        %     use_base64                     true to write numeric arrays as
        %                                    $b64value
        %     base64_array_length_threshold  write arrays longer than this as
        %                                    $b64value. -1 (default) disables
        %     embed_service_definitions      ignored by JsonEncodeValue
        %     use_embedded_service_definitions
        %                                    false to ignore the service
        %                                    definitions embedded in decoded
        %                                    documents. true (default) uses
        %                                    them for types that are not known
        %
        %   Named types must be registered with RobotRaconteur.RegisterServiceType,
        %   or pulled by options.client.
        %
        %   Example:
        %
        %       json = RobotRaconteur.JsonEncodeValue([1;2;3], 'double[]');
        %       c = RobotRaconteur.ConnectService('rr+tcp://localhost:2354?service=Create');
        %       json = RobotRaconteur.JsonEncodeValue(s, 'experimental.create3.CreateState', struct('client', c));
        %
        %   See also RobotRaconteur.JsonDecodeValue RobotRaconteur.JsonEncodeDocument
			if (nargin < 3)
				json=RobotRaconteurMex('JsonEncodeValue',value,type);
			else
				json=RobotRaconteurMex('JsonEncodeValue',value,type,RobotRaconteur.JsonOptions(options));
			end
		end

		function value=JsonDecodeValue(json,type,options)
        % RobotRaconteur.JsonDecodeValue Decode a JSON value of a known type,
        % without the document root
        %   value = RobotRaconteur.JsonDecodeValue(json, type) decodes json to a
        %   value of type. type is the Robot Raconteur type of the value as a type
        %   string, with named types fully qualified. The value is returned as it
        %   is for a property of that type.
        %
        %   value = RobotRaconteur.JsonDecodeValue(json, type, options) also sets
        %   the options, as for RobotRaconteur.JsonEncodeValue. Use options.client
        %   to find named types pulled by a client.
        %
        %   See also RobotRaconteur.JsonEncodeValue RobotRaconteur.JsonDecodeDocument
			if (nargin < 3)
				value=RobotRaconteurMex('JsonDecodeValue',json,type);
			else
				value=RobotRaconteurMex('JsonDecodeValue',json,type,RobotRaconteur.JsonOptions(options));
			end
		end

		function json=JsonEncodeDocument(value,type,options)
        % RobotRaconteur.JsonEncodeDocument Encode a value as a JSON document
        %   json = RobotRaconteur.JsonEncodeDocument(value, type) encodes value as
        %   a JSON document. The document root states the type, so
        %   RobotRaconteur.JsonDecodeDocument does not need it.
        %
        %   json = RobotRaconteur.JsonEncodeDocument(value, type, options) also
        %   sets the options, as for RobotRaconteur.JsonEncodeValue. With
        %   options.embed_service_definitions true, the document includes the
        %   service definitions it uses.
        %
        %   See also RobotRaconteur.JsonDecodeDocument RobotRaconteur.JsonEncodeValue
			if (nargin < 3)
				json=RobotRaconteurMex('JsonEncodeDocument',value,type);
			else
				json=RobotRaconteurMex('JsonEncodeDocument',value,type,RobotRaconteur.JsonOptions(options));
			end
		end

		function [value,type]=JsonDecodeDocument(json,options)
        % RobotRaconteur.JsonDecodeDocument Decode a JSON document
        %   [value, type] = RobotRaconteur.JsonDecodeDocument(json) decodes a JSON
        %   document to its value, and returns the type stated by the document.
        %   Named types must be registered with RobotRaconteur.RegisterServiceType.
        %
        %   [value, type] = RobotRaconteur.JsonDecodeDocument(json, options) also
        %   sets the options, as for RobotRaconteur.JsonEncodeValue. Use
        %   options.client to find named types pulled by a client.
        %
        %   A document may embed the service definitions of types that are not
        %   known. A document that embeds a different definition with the name of
        %   a known one is rejected. Set options.use_embedded_service_definitions
        %   to false to ignore embedded definitions in untrusted documents.
        %
        %   See also RobotRaconteur.JsonEncodeDocument RobotRaconteur.JsonDecodeValue
			if (nargin < 2)
				[value,type]=RobotRaconteurMex('JsonDecodeDocument',json);
			else
				[value,type]=RobotRaconteurMex('JsonDecodeDocument',json,RobotRaconteur.JsonOptions(options));
			end
		end

		function options=JsonOptions(options)
        % RobotRaconteur.JsonOptions Convert JSON options for the native module
        %   Used by the Json functions: replaces options.client, a client
        %   object reference, with its stub reference.
			if (~isstruct(options) || numel(options) ~= 1)
				error('RobotRaconteur:InvalidArgument','JSON options must be a struct');
			end
			if (isfield(options,'client'))
				c=options.client;
				options=rmfield(options,'client');
				if (~isempty(c))
					if (~isa(c,'RobotRaconteurObject'))
						error('RobotRaconteur:InvalidArgument','JSON option client must be a Robot Raconteur client object');
					end
					options.client_stub=rrclientid(c);
				end
			end
		end

		function StartLocalClient(nodeid)
        % RobotRaconteur.StartLocalClient Set the identity of the node for local
        % client connections
        %   RobotRaconteur.StartLocalClient(nodename) Start the local transport as a
        %   client, using nodename as the NodeName. The NodeID of the node is
        %   loaded from local storage, or created and saved if it does not exist.
        %
        %   RobotRaconteur.StartLocalClient(nodeid) If the argument contains '{',
        %   it is treated as a NodeID string and the NodeID of the node is set to
        %   that value.
        %
        %   The local transport is used to communicate with other nodes on the same
        %   computer. MATLAB clients do not normally need to call this function.
        %   Call it before any connections are made.
        %
        %   See also RobotRaconteur.StartLocalServer
			RobotRaconteurMex('StartLocalClient',nodeid);
        end

		function StartLocalServer(nodeid)
        % RobotRaconteur.StartLocalServer Start the local transport server
        %   RobotRaconteur.StartLocalServer(nodename) Start the local transport
        %   server, using nodename as the NodeName. The NodeID of the node is
        %   loaded from local storage, or created and saved if it does not exist.
        %
        %   RobotRaconteur.StartLocalServer(nodeid) If the argument contains '{',
        %   it is treated as a NodeID string and the server is started using that
        %   NodeID.
        %
        %   The local transport accepts connections from other nodes on the same
        %   computer. This function is only used when MATLAB acts as a service.
        %   Call it before any other Robot Raconteur functions are used in the
        %   MATLAB session, and before RobotRaconteur.StartTcpServer.
        %
        %   Example:
        %
        %       RobotRaconteur.StartLocalServer('experimental.my_matlab_service');
        %       RobotRaconteur.StartTcpServer(62222);
        %
        %   See also RobotRaconteur.StartTcpServer RobotRaconteur.RegisterService
			RobotRaconteurMex('StartLocalServer',nodeid);
        end

        function StartTcpServer(port)
        % RobotRaconteur.StartTcpServer Start the TCP transport server
        %   RobotRaconteur.StartTcpServer(port) Start listening for TCP connections
        %   on port. port may be a number or a string. If port is 0, a free port is
        %   selected and printed. Use RobotRaconteur.GetTcpListenPort to read the
        %   port that was selected.
        %
        %   This function is only used when MATLAB acts as a service. Port 48653 is
        %   reserved for the Robot Raconteur port sharer. Call
        %   RobotRaconteur.StartLocalServer before this function so the node has a
        %   NodeName and a NodeID.
        %
        %   Example:
        %
        %       RobotRaconteur.StartLocalServer('experimental.my_matlab_service');
        %       RobotRaconteur.StartTcpServer(62222);
        %
        %   See also RobotRaconteur.StartLocalServer RobotRaconteur.GetTcpListenPort
        %   RobotRaconteur.StartTcpServerUsingPortSharer
           RobotRaconteurMex('StartTcpServer',int32(port));
        end

		function StartTcpServerUsingPortSharer()
        % RobotRaconteur.StartTcpServerUsingPortSharer Start the TCP transport
        % server using the port sharer
        %   RobotRaconteur.StartTcpServerUsingPortSharer() Start the TCP transport
        %   server using the TCP port sharer. The port sharer is a separate program
        %   that accepts incoming connections on the official Robot Raconteur port
        %   48653 and forwards them to nodes based on the NodeID and/or NodeName
        %   requested by the client.
        %
        %   This function is only used when MATLAB acts as a service.
        %
        %   See also RobotRaconteur.IsTcpPortSharerRunning
        %   RobotRaconteur.StartTcpServer
			RobotRaconteurMex('StartTcpServerUsingPortSharer');
		end

		function port=GetTcpListenPort()
        % RobotRaconteur.GetTcpListenPort Get the port the TCP server is listening on
        %   port = RobotRaconteur.GetTcpListenPort() returns the TCP port the server
        %   is listening on, as an int32. This is useful when
        %   RobotRaconteur.StartTcpServer was called with port 0.
        %
        %   See also RobotRaconteur.StartTcpServer
			port=RobotRaconteurMex('GetTcpListenPort');
		end

		function ret=IsTcpPortSharerRunning()
        % RobotRaconteur.IsTcpPortSharerRunning Check if the port sharer is running
        %   ret = RobotRaconteur.IsTcpPortSharerRunning() returns true if the TCP
        %   port sharer is running and connected, otherwise false.
        %
        %   See also RobotRaconteur.StartTcpServerUsingPortSharer
			ret=RobotRaconteurMex('IsTcpPortSharerRunning');
		end

		function LoadTlsNodeCertificate()
        % RobotRaconteur.LoadTlsNodeCertificate Load the TLS certificate for the node
        %   RobotRaconteur.LoadTlsNodeCertificate() loads the TLS certificate for
        %   the node from the system. The certificate must have been issued for the
        %   NodeID of the node. See the Robot Raconteur security documentation for
        %   where certificates are stored.
        %
        %   This function is only used when MATLAB acts as a service. Clients do
        %   not need a certificate to connect to services that use TLS.
        %
        %   See also RobotRaconteur.IsTlsNodeCertificateLoaded
			RobotRaconteurMex('LoadTlsNodeCertificate');
		end

		function ret=IsTlsNodeCertificateLoaded()
        % RobotRaconteur.IsTlsNodeCertificateLoaded Check if a TLS certificate is
        % loaded
        %   ret = RobotRaconteur.IsTlsNodeCertificateLoaded() returns true if a
        %   TLS certificate has been loaded for the node, otherwise false.
        %
        %   See also RobotRaconteur.LoadTlsNodeCertificate
			ret=RobotRaconteurMex('IsTlsNodeCertificateLoaded');
		end

		function RegisterService(name, type, obj, security)
        % RobotRaconteur.RegisterService Register a MATLAB object as a service
        %   RobotRaconteur.RegisterService(name, type, obj) registers obj as a
        %   service named name. type is the fully qualified object type of obj,
        %   for example 'experimental.my_service.MyObject'. The service definition
        %   containing type must first be registered with
        %   RobotRaconteur.RegisterServiceType.
        %
        %   RobotRaconteur.RegisterService(name, type, obj, authdata) registers the
        %   service and requires clients to authenticate. authdata is a string in
        %   the same format as a PasswordFileUserAuthenticator password file. Each
        %   line contains a username, the MD5 hash of the password, and a comma
        %   separated list of privileges, for example:
        %
        %       myusername 34819d7beeabb9260a5c854bc85b3e44 objectlock
        %
        %   obj must be an instance of a classdef class that inherits from handle.
        %   MATLAB service objects may only have property, function, and event
        %   members. Properties map to class properties, functions map to class
        %   methods, and events map to class events. Fire an event using notify. To
        %   pass event parameters, use RobotRaconteurEventData with the parameters
        %   stored in a cell column vector.
        %
        %   MATLAB is single threaded, so requests from clients are only executed
        %   when RobotRaconteur.ProcessServerRequests is called.
        %
        %   Example:
        %
        %       RobotRaconteur.StartLocalServer('experimental.my_matlab_service');
        %       RobotRaconteur.StartTcpServer(62222);
        %       RobotRaconteur.RegisterServiceType(fileread('experimental.my_service.robdef'));
        %       o = MyServiceObject();
        %       RobotRaconteur.RegisterService('my_service', ...
        %           'experimental.my_service.MyObject', o);
        %       while true
        %           RobotRaconteur.ProcessServerRequests(1);
        %           notify(o, 'my_event', RobotRaconteurEventData({int32(10)}));
        %       end
        %
        %   See also RobotRaconteur.RegisterServiceType
        %   RobotRaconteur.ProcessServerRequests RobotRaconteur.CloseService
        %   RobotRaconteurEventData
			if (nargin==3)
				RobotRaconteurMex('RegisterService', name, type, obj);
			else
				RobotRaconteurMex('RegisterService', name, type, obj, security);
			end
		end

		function CloseService(name)
        % RobotRaconteur.CloseService Close a service
        %   RobotRaconteur.CloseService(name) closes a service previously
        %   registered with RobotRaconteur.RegisterService. Services are closed
        %   automatically when the node is shut down, so this function is rarely
        %   used.
        %
        %   See also RobotRaconteur.RegisterService
			RobotRaconteurMex('CloseService', name);

		end

		function ProcessServerRequests(timeout)
        % RobotRaconteur.ProcessServerRequests Execute pending requests for MATLAB
        % services
        %   RobotRaconteur.ProcessServerRequests(timeout) waits up to timeout
        %   seconds for client requests to arrive, and then executes the pending
        %   requests for all services registered with RobotRaconteur.RegisterService.
        %   timeout is limited to 10 seconds. If timeout is omitted, 10 seconds is
        %   used.
        %
        %   MATLAB is single threaded, so it cannot execute service requests in the
        %   background. Call this function repeatedly in a loop while the service
        %   is running.
        %
        %   See also RobotRaconteur.RegisterService RobotRaconteur.ProcessRequests
			if (nargin==0)
				RobotRaconteurMex('ProcessServerRequests',10);
			else
				if (timeout>10)
					timeout=10;
				end
				RobotRaconteurMex('ProcessServerRequests',timeout);
			end

		end

        function Shutdown()
        % RobotRaconteur.Shutdown Shut down the Robot Raconteur node
        %     RobotRaconteur.Shutdown() closes all connections and services, shuts
        %     down the node, and unloads the mex file. The node is shut down when
        %     MATLAB exits or the mex file is unloaded, so it is not normally
        %     necessary to call this function. Do not call it unless specifically
        %     instructed.

           RobotRaconteurMex('Shutdown');
           clear RobotRaconteurMex
        end

		function timeout=getRequestTimeout()
        % RobotRaconteur.getRequestTimeout Get the request timeout in seconds
        %   timeout = RobotRaconteur.getRequestTimeout() returns the request timeout
        %   in seconds. Requests are used by Robot Raconteur when a response is
        %   expected, for example during a property get or set, or a function call.
        %   Timeouts prevent a request from waiting forever. The default timeout is
        %   15 seconds.
        %
        %   Users do not normally need to adjust the request timeout.
        %
        %   See also RobotRaconteur.setRequestTimeout

			timeout=RobotRaconteurMex('GetRequestTimeout');
		end

		function setRequestTimeout(timeout)
        % RobotRaconteur.setRequestTimeout Set the request timeout in seconds
        %   RobotRaconteur.setRequestTimeout(timeout) sets the request timeout in
        %   seconds. Requests are used by Robot Raconteur when a response is
        %   expected, for example during a property get or set, or a function call.
        %   Timeouts prevent a request from waiting forever. The default timeout is
        %   15 seconds.
        %
        %   Users do not normally need to adjust the request timeout.
        %
        %   See also RobotRaconteur.getRequestTimeout

			RobotRaconteurMex('SetRequestTimeout',timeout);
		end

		function timeout=getTransportTimeout()
        % RobotRaconteur.getTransportTimeout Get the TCP transport receive timeout
        % in seconds
        %   timeout = RobotRaconteur.getTransportTimeout() returns the default
        %   receive timeout of the TCP transport in seconds. If no messages are
        %   received on a connection within this time, the connection is assumed to
        %   be lost. The default is 15 seconds.
        %
        %   Users do not normally need to adjust the transport timeout.
        %
        %   See also RobotRaconteur.setTransportTimeout
        %   RobotRaconteur.getRequestTimeout
			timeout=RobotRaconteurMex('GetTransportTimeout');
		end

		function setTransportTimeout(timeout)
        % RobotRaconteur.setTransportTimeout Set the TCP transport receive timeout
        % in seconds
        %   RobotRaconteur.setTransportTimeout(timeout) sets the default receive
        %   timeout of the TCP transport in seconds. If no messages are received on
        %   a connection within this time, the connection is assumed to be lost.
        %   The default is 15 seconds.
        %
        %   Users do not normally need to adjust the transport timeout.
        %
        %   See also RobotRaconteur.getTransportTimeout
        %   RobotRaconteur.setRequestTimeout
			RobotRaconteurMex('SetTransportTimeout',timeout);
		end

		function level=GetLogLevel()
        % RobotRaconteur.GetLogLevel Get the current log level
        %     level = RobotRaconteur.GetLogLevel() returns the current log level as
        %     a string. Robot Raconteur provides detailed logging with multiple log
        %     levels. The available log levels are 'DISABLE', 'FATAL', 'ERROR',
        %     'WARNING', 'INFO', 'DEBUG', and 'TRACE'.
        %
        %     Logs are sent to stderr on the system terminal by default. If using
        %     Windows, or a terminal is not available, use
        %     RobotRaconteur.OpenLogFile to save the log to a file.
        %
        %     See also RobotRaconteur.SetLogLevel
        %     RobotRaconteur.OpenLogFile
			level=RobotRaconteurMex('GetLogLevel');
		end

		function SetLogLevel(level)
        % RobotRaconteur.SetLogLevel Set the log level
        %     RobotRaconteur.SetLogLevel(level) sets the log level. Robot Raconteur
        %     provides detailed logging with multiple log levels. The available log
        %     levels are 'DISABLE', 'FATAL', 'ERROR', 'WARNING', 'INFO', 'DEBUG',
        %     and 'TRACE'. The level is not case sensitive. The default log level
        %     is 'WARNING'.
        %
        %     Logs are sent to stderr on the system terminal by default. If using
        %     Windows, or a terminal is not available, use
        %     RobotRaconteur.OpenLogFile to save the log to a file.
        %
        %     Example:
        %
        %       RobotRaconteur.SetLogLevel('DEBUG');
        %
        %     See also RobotRaconteur.GetLogLevel
        %     RobotRaconteur.OpenLogFile
			RobotRaconteurMex('SetLogLevel',level);
		end

		function OpenLogFile(filename)
        % RobotRaconteur.OpenLogFile Open a log file and direct log
        % messages to file instead of stderr
        %    RobotRaconteur.OpenLogFile(filename) Opens a plain text file
        %    at filename, and directs log messages to the file. By default
        %    the logs are sent to stderr, but on Windows or when a terminal
        %    is not available, these log messages will not be shown. Save
        %    the log to a file so they can be reviewed.
        %
        %    Example:
        %
        %       % Open the log file in the current working directory
        %       RobotRaconteur.OpenLogFile('robotraconteur-log.txt');
        %
        %       % Increase the log level to show more information
        %       RobotRaconteur.SetLogLevel('DEBUG');
        %
        %   See also RobotRaconteur.CloseLogFile RobotRaconteur.SetLogLevel

			RobotRaconteurMex('OpenLogFile',filename);
		end

		function CloseLogFile()
        % RobotRaconteur.CloseLogFile Close the log file previously opened
        % with RobotRaconteur.OpenLogFile
        %
        %   Example:
        %
        %       % Open the log file in the current working directory
        %       RobotRaconteur.OpenLogFile('robotraconteur-log.txt');
        %
        %       % Do some activity that needs to be logged
        %
        %       RobotRaconteur.CloseLogFile()

			RobotRaconteurMex('CloseLogFile');
		end
	end

end
