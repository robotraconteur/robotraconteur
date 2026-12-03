function c=RobotRaconteurEventListener(objecttype,objectid,connectionid)
%RobotRaconteurEventListener Storage handle for active event connection
%    Returned by addlistener for RobotRaconteurObject. Use delete to
%    remove the event listener.
%
%    See also RobotRaconteurObject, RobotRaconteurObject/addlistener

c=struct;
c.objecttype=objecttype;
c.objectid=objectid;
c.connectionid=connectionid;
c=class(c,'RobotRaconteurEventListener');
