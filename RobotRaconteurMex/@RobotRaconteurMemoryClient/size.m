function n=size(obj)
%size Return the dimensions of the memory
%
%    See also RobotRaconteurMemoryClient

n=RobotRaconteurMex('MemoryOp',obj.rrobjecttype,obj.rrstubid,obj.rrmembername,'size');
