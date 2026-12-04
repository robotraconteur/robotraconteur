function empty_structure=createstructure(obj,structure_type)
%createstructure Create a structure with fields set to default values
%
%    See also RobotRaconteur.CreateStructure

    empty_structure=RobotRaconteurMex('CreateStructure',obj.rrobjecttype,obj.rrstubid,structure_type);
