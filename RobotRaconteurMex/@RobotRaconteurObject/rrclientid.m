function id=rrclientid(obj)
%rrclientid The object type and stub id of the client, as double([objecttype stubid])
%    Used by the RobotRaconteur Json functions for their client option.
id=double([obj.rrobjecttype obj.rrstubid]);
