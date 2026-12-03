function n=numel(obj)
%numel Return the number of elements in the memory
%
%    See also RobotRaconteurMemoryClient

n=RobotRaconteurMex('MemoryOp',obj.rrobjecttype,obj.rrstubid,obj.rrmembername,'numel');
