function RobotRaconteurObjectServerConnectEvent(obj, eventname, skelid)
%RobotRaconteurObjectServerConnectEvent Internal use only
%    Connects an event of a MATLAB service object to the Robot Raconteur
%    service. Called by RobotRaconteurMex when a service is registered.

cb=@(src,event_)(RobotRaconteurObjectServerDispatchEvent(skelid,eventname,event_));
addlistener(obj,eventname,cb);
