function n=ndims(obj)
%ndims Return the number of dimensions of the memory
%
%    See also RobotRaconteurMemoryClient

n=RobotRaconteurMex('MemoryOp',obj.rrobjecttype,obj.rrstubid,obj.rrmembername,'ndims');
