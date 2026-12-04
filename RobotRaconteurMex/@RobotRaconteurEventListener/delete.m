function delete(c)
%delete Remove the event listener
%
%    See also RobotRaconteurObject/addlistener

RobotRaconteurMex('deletelistener',c.objecttype,c.objectid,c.connectionid);
