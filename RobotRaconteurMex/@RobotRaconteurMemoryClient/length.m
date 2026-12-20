function n=length(obj)
%length Return the length of the largest dimension of the memory
%
%    See also RobotRaconteurMemoryClient

n=max(RobotRaconteurMex('MemoryOp',obj.rrobjecttype,obj.rrstubid,obj.rrmembername,'size'));
