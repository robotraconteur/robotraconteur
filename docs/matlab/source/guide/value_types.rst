Value Types
===========

Each Robot Raconteur value type has a corresponding MATLAB data type. Scalars, strings, numeric arrays, structures,
and multidimensional arrays map directly to MATLAB data types. The following table shows how the types map between
Robot Raconteur and MATLAB:

.. list-table::
   :header-rows: 1
   :widths: 25 30 45

   * - Robot Raconteur
     - MATLAB
     - Notes
   * - ``double``, ``single``
     - ``double``, ``single``
     -
   * - ``int8``, ``uint8``, ``int16``, ``uint16``, ``int32``, ``uint32``, ``int64``, ``uint64``
     - ``int8``, ``uint8``, ``int16``, ``uint16``, ``int32``, ``uint32``, ``int64``, ``uint64``
     -
   * - ``cdouble``, ``csingle``
     - complex ``double``, complex ``single``
     -
   * - ``bool``
     - ``logical``
     -
   * - ``string``
     - ``char`` row vector
     - Old style MATLAB strings
   * - ``N[]``
     - column vector of type ``N``
     - All arrays are column vectors
   * - ``N[*]``
     - array of type ``N``
     - Multidimensional arrays are normal MATLAB arrays
   * - ``T{int32}``, ``T{string}``
     - ``containers.Map``
     - Keys are ``int32`` or ``char``
   * - ``T{list}``
     - cell column vector
     -
   * - ``structure``
     - ``struct``
     - Fields must match the structure definition
   * - ``pod``
     - ``struct``
     - Arrays of pods are struct arrays
   * - ``namedarray``
     - numeric array of the element type
     - One additional dimension
   * - ``enum``
     - ``int32``
     -
   * - ``varvalue``
     - :py:class:`RobotRaconteurVarValue`
     - Stores the value and its type
   * - ``varobject``
     - :py:class:`RobotRaconteurObject`
     -

The examples on this page use the ``experimental.value_types`` example service in
`examples/features/value_types <https://github.com/robotraconteur/robotraconteur/tree/master/examples/features/value_types>`_.

Numeric Types and Arrays
------------------------

MATLAB numbers are ``double`` by default. When passing numbers to Robot Raconteur, the type must match the type in the
service definition. Use the type name as a function to convert values, for example ``int32(359)`` or
``uint8([10; 20])``. Values received from a service have the type in the service definition.

Arrays are column vectors. Multidimensional arrays use normal MATLAB arrays with the same dimensions as the Robot
Raconteur array.

.. literalinclude:: ../../../../examples/features/value_types/matlab/numeric_value_types.m
    :language: matlab

Strings
-------

Strings use old style MATLAB character vectors, for example ``'a string'``. Values received from a service are
character vectors.

.. literalinclude:: ../../../../examples/features/value_types/matlab/string_value_type.m
    :language: matlab

Structures
----------

Robot Raconteur structures map to MATLAB structures. The MATLAB structure must have the same fields as the structure
definition, and each field must have the correct type. :py:meth:`RobotRaconteur.CreateStructure` creates a structure
with every field set to a default value, which helps avoid missing fields or fields with the wrong type. A structure
can also be created with ``struct``.

.. literalinclude:: ../../../../examples/features/value_types/matlab/struct_value_types.m
    :language: matlab

Pods
----

Pods are also MATLAB structures. Arrays of pods are MATLAB struct arrays, and can be indexed like other arrays.

.. literalinclude:: ../../../../examples/features/value_types/matlab/pod_value_types.m
    :language: matlab

Namedarrays
-----------

Namedarrays are mapped to their element numeric type. The named fields are flattened into the first dimension of the
array. For example, a ``MyVector3`` namedarray with three ``double`` fields is a 3x1 ``double`` array, and a
``MyVector3[]`` array of two vectors is a 3x2 ``double`` array.

.. literalinclude:: ../../../../examples/features/value_types/matlab/namedarray_value_types.m
    :language: matlab

Maps and Lists
--------------

Maps use the MATLAB ``containers.Map`` type. The key type must be ``int32`` for ``T{int32}`` maps, or ``char`` for
``T{string}`` maps. Lists are cell column vectors.

.. literalinclude:: ../../../../examples/features/value_types/matlab/container_value_types.m
    :language: matlab

Varvalue
--------

``varvalue`` can hold any Robot Raconteur value type. MATLAB does not carry enough type information to know which
Robot Raconteur type a value has, so :py:class:`RobotRaconteurVarValue` stores the value together with its type. The
``data`` property holds the value, and the ``datatype`` property holds the type as a string, in the same format used
in service definitions.

.. literalinclude:: ../../../../examples/features/value_types/matlab/varvalue_value_types.m
    :language: matlab

Null Values
-----------

Null values are represented by ``missing``. Structures, maps, lists, ``varvalue``, and ``varobject`` may be null.
Numbers, arrays, strings, pods, namedarrays, and enums may not be null.

.. literalinclude:: ../../../../examples/features/value_types/matlab/null_value_types.m
    :language: matlab
