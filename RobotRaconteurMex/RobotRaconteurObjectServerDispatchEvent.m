% cSpell: ignore evnt
function RobotRaconteurObjectServerDispatchEvent(skelid,eventname,evnt)
%RobotRaconteurObjectServerDispatchEvent Internal use only
%    Sends an event fired by a MATLAB service object to connected clients.

p={};
try
p=evnt.Parameters;
catch
end

RobotRaconteurMex('DispatchSkelEvent',skelid,eventname,p);
