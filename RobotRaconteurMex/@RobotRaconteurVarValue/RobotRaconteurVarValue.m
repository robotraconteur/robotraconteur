classdef (ConstructOnLoad) RobotRaconteurVarValue < handle
   %RobotRaconteurVarValue Value with an explicit Robot Raconteur type
   %    v = RobotRaconteurVarValue(data, datatype) stores data together with
   %    datatype, the Robot Raconteur type of the data as a string in service
   %    definition format, for example 'double[]', 'string', or
   %    'experimental.value_types.MyStructure'.
   %
   %    MATLAB does not carry enough type information to know which Robot
   %    Raconteur type a value has, so RobotRaconteurVarValue is used where
   %    the service definition uses the varvalue type. Values of type
   %    varvalue received from a service are also returned as
   %    RobotRaconteurVarValue. The data property holds the value and the
   %    datatype property holds the type.
   %
   %    RobotRaconteurVarValue is also used for the values of the credentials
   %    map passed to RobotRaconteur.ConnectService.
   %
   %    Example:
   %
   %        c.p_varvalue_double_array = RobotRaconteurVarValue([1.1; 2.2], 'double[]');
   %        b = c.p_varvalue_double_array;
   %        disp(b.datatype);
   %
   %    See also RobotRaconteurValueTypes
   properties
      data
      datatype
   end

   methods
      function this = RobotRaconteurVarValue(data, datatype)
         this.data = data;
         this.datatype = datatype;
      end
   end
end
