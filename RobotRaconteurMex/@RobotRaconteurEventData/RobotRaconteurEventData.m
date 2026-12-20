classdef (ConstructOnLoad) RobotRaconteurEventData < event.EventData
   %RobotRaconteurEventData Event data used to fire events from MATLAB services
   %    data = RobotRaconteurEventData(parameters) creates event data that
   %    holds the parameters of a Robot Raconteur event. parameters is a
   %    cell column vector with one entry for each event parameter, in the
   %    order the parameters are declared in the service definition.
   %
   %    Used with notify when a MATLAB object is registered as a service
   %    with RobotRaconteur.RegisterService:
   %
   %        notify(o, 'testevent2', RobotRaconteurEventData({int32(10); int32(i)}))
   %
   %    Events without parameters can be fired with notify(o, 'eventname').
   %
   %    See also RobotRaconteur.RegisterService
   properties
      Parameters
   end

   methods
      function data = RobotRaconteurEventData(parameters)
         data.Parameters = parameters;
      end
   end
end
