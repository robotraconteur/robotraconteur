# Java Value Types

Each Robot Raconteur value type has a corresponding Java type. The type used for a member is set by the code that
`RobotRaconteurGen` generates (see [Thunk Source Generation](java_thunk_generation.html)). The following table shows
the mapping:

| Robot Raconteur Type | Java Type | Notes |
| ---                  | ---       | ---   |
| `double`             | `double`  |       |
| `single`             | `float`   |       |
| `int8`               | `byte`    |       |
| `uint8`              | [UnsignedByte](../UnsignedByte.html) |  |
| `int16`              | `short`   |       |
| `uint16`             | [UnsignedShort](../UnsignedShort.html) |  |
| `int32`              | `int`     |       |
| `uint32`             | [UnsignedInt](../UnsignedInt.html) |  |
| `int64`              | `long`    |       |
| `uint64`             | [UnsignedLong](../UnsignedLong.html) |  |
| `cdouble`            | [CDouble](../CDouble.html) |  |
| `csingle`            | [CSingle](../CSingle.html) |  |
| `bool`               | `boolean` |       |
| `double[]`           | `double[]` |      |
| `single[]`           | `float[]` |       |
| `int8[]`             | `byte[]`  |       |
| `uint8[]`            | [UnsignedBytes](../UnsignedBytes.html) |  |
| `int16[]`            | `short[]` |       |
| `uint16[]`           | [UnsignedShorts](../UnsignedShorts.html) |  |
| `int32[]`            | `int[]`   |       |
| `uint32[]`           | [UnsignedInts](../UnsignedInts.html) |  |
| `int64[]`            | `long[]`  |       |
| `uint64[]`           | [UnsignedLongs](../UnsignedLongs.html) |  |
| `cdouble[]`          | `CDouble[]` |     |
| `csingle[]`          | `CSingle[]` |     |
| `bool[]`             | `boolean[]` |     |
| `N[*]`               | [MultiDimArray](../MultiDimArray.html) | Multidimensional array of numeric type `N` |
| `string`             | `String`  | Always UTF-8 on the wire |
| `struct`             | generated class | Implements [RRStructure](../RRStructure.html) |
| `pod`                | generated class | Implements [RRPod](../RRPod.html) |
| `T[]` where `T` is a `pod` | `T[]` | Java array of the generated class |
| `T[*]` where `T` is a `pod` | [PodMultiDimArray](../PodMultiDimArray.html) |  |
| `namedarray`         | generated class | Implements [RRNamedArray](../RRNamedArray.html) |
| `T[]` where `T` is a `namedarray` | `T[]` | Java array of the generated class |
| `T[*]` where `T` is a `namedarray` | [NamedMultiDimArray](../NamedMultiDimArray.html) |  |
| `enum`               | generated Java `enum` | See [Constants and Enums](java_constants.html) |
| `T{int32}`           | `Map<Integer,T>` | See [Map and List Container Types](#map-and-list-container-types) |
| `T{string}`          | `Map<String,T>` |  |
| `T{list}`            | `List<T>` |       |
| `varvalue`           | `Object` |        |
| `varobject`          | `Object` | Only used with `objref` members |

Fixed-length and maximum-length arrays such as `double[3]` or `double[10-]` use the same Java type as `double[]`.
Fixed-shape multidimensional arrays such as `double[3,3]` use [MultiDimArray](../MultiDimArray.html). The lengths are
checked when the value is sent.

**Value types are passed by value, meaning that the data is copied between nodes. Changing the local data does not
change the remote data. Send the changed data with a member to update the remote copy.**

## Null Values

Java arrays, `String`, and the generated classes are reference types and can be `null`. Numeric arrays, strings, and
multidimensional arrays are not nullable in Robot Raconteur, so sending `null` for one of these types results in an
error. Structures, `varvalue`, and containers may be `null`. Check structures received from a remote node for `null`
before using them.

## Numeric Types and Arrays

Signed integers and floating point numbers use the Java primitive types. Java has no unsigned integer types, so
Robot Raconteur uses small wrapper classes. Each has a public `value` field that holds the raw bits in the signed
Java type of the same size:

| Robot Raconteur | Scalar class | `value` field | Array class | `value` field |
| ---             | ---          | ---           | ---         | ---           |
| `uint8`  | [UnsignedByte](../UnsignedByte.html)   | `byte`  | [UnsignedBytes](../UnsignedBytes.html)   | `byte[]`  |
| `uint16` | [UnsignedShort](../UnsignedShort.html) | `short` | [UnsignedShorts](../UnsignedShorts.html) | `short[]` |
| `uint32` | [UnsignedInt](../UnsignedInt.html)     | `int`   | [UnsignedInts](../UnsignedInts.html)     | `int[]`   |
| `uint64` | [UnsignedLong](../UnsignedLong.html)   | `long`  | [UnsignedLongs](../UnsignedLongs.html)   | `long[]`  |

The array classes are constructed from an existing array, or with a length. `get(i)` returns one element as the
scalar class:

```java
UnsignedBytes data = new UnsignedBytes(new byte[] {69, 16, 60, 16});
UnsignedBytes buffer = new UnsignedBytes(1024); // 1024 zero elements
UnsignedByte b = data.get(1);

UnsignedInt flags = new UnsignedInt(0x800);
// Convert to a non-negative long when the value may exceed Integer.MAX_VALUE
long flags_long = Integer.toUnsignedLong(flags.value);
```

Use `Byte.toUnsignedInt()`, `Short.toUnsignedInt()`, `Integer.toUnsignedLong()`, and `Long.toUnsignedString()` to
read the values as unsigned numbers.

Complex numbers use [CDouble](../CDouble.html) and [CSingle](../CSingle.html), which have public `real` and `imag`
fields:

```java
CDouble c = new CDouble(1.23, 4.56);
CDouble[] c_array = new CDouble[] {new CDouble(1, 0), new CDouble(0, 1)};
```

### Multidimensional Arrays

Numeric multidimensional arrays use [MultiDimArray](../MultiDimArray.html). It has two public fields: `dims`, an
`int[]` with the shape of the array, and `array`, an `Object` that holds a flat Java array of the elements (for
example `double[]` or `UnsignedBytes`). **The elements are stored in column-major (Fortran) order.**

```java
// A 3x2 array of double. Element (i,j) is at index i + j*3
MultiDimArray a = new MultiDimArray(new int[] {3, 2}, new double[6]);
double[] a_data = (double[])a.array;
a_data[1 + 1 * 3] = 5.5; // element (1,1)

// A multidimensional uint8 array
MultiDimArray img = new MultiDimArray(new int[] {240, 320, 3}, new UnsignedBytes(240 * 320 * 3));
```

## Strings

Strings use `java.lang.String`. Strings may be stored in containers such as `string{list}` (`List<String>`) and
`string{int32}` (`Map<Integer,String>`), but not in arrays.

## Structure Types

Structures are defined in service definitions with the `struct` keyword. `RobotRaconteurGen` generates a class for
each structure, with a public field for each structure field. The fields start as `null` or zero, so array and
structure fields must be set before the structure is sent. Consider:

```
service experimental.struct_example

struct MyStruct
    field double a
    field double[] b
    field uint32 c
end
```

To create and use the structure in Java:

```java
import experimental.struct_example.*;

MyStruct my_struct = new MyStruct();
my_struct.a = 10;
my_struct.b = new double[10];
my_struct.b[2] = 5.7;
my_struct.c = new UnsignedInt(42);
```

Structures may contain any value type, including other structures, and may be stored in `list` and `map`
containers. They may not be stored in arrays.

## Pod Types

Pods are defined with the `pod` keyword. They are similar to structures, but every pod of a type has the same size,
and pods can be stored in arrays and multidimensional arrays. Pods can contain numeric types, fixed- or
maximum-length numeric arrays, fixed-shape numeric multidimensional arrays, other pods, and namedarrays.

The generated class has a public field for each pod field. A multidimensional array field of a pod is stored as a
flat Java array in column-major order. Arrays of pods are plain Java arrays of the generated class. Multidimensional
arrays of pods use [PodMultiDimArray](../PodMultiDimArray.html), which has the public fields `dims` and `pod_array`:

```java
// testpod2 is a pod type generated from a service definition
PodMultiDimArray s = new PodMultiDimArray(new int[] {3, 3}, new testpod2[9]);
testpod2[] s_array = (testpod2[])s.pod_array;
for (int i = 0; i < s_array.length; i++)
{
    s_array[i] = new testpod2();
}
```

## Namedarray Types

Namedarrays are defined with the `namedarray` keyword. A namedarray can be viewed either as a structure with named
fields, or as a numeric array. All fields use the same numeric type. An example is a three element vector:

```
namedarray Vector3
    field double x
    field double y
    field double z
end
```

The generated `Vector3` class has the public fields `x`, `y`, and `z`. The constructor initializes the fields to
zero. The generated class also has methods to convert to and from the numeric array view:

* `getNumericArray()` returns the fields as a new numeric array (`double[]` in this example)
* `getNumericArray(buffer, offset)` copies the fields into an existing array
* `assignFromNumericArray(buffer, offset)` sets the fields from an array
* static `getNumericArray(Vector3[] s)`, `getNumericArray(Vector3[] s, double[] a, int offset)`, and
  `assignFromNumericArray(Vector3[] s, double[] a, int offset)` work on arrays of the namedarray

```java
Vector3 v = new Vector3();
v.y = 2;
double[] a = v.getNumericArray(); // {0.0, 2.0, 0.0}

Vector3 v2 = new Vector3();
v2.assignFromNumericArray(new double[] {1, 2, 3}, 0);
```

Arrays of namedarrays are plain Java arrays of the generated class. Multidimensional arrays of namedarrays use
[NamedMultiDimArray](../NamedMultiDimArray.html), which has the public fields `dims` and `namedarray_array`.

## Map and List Container Types

Containers hold other values in a map or a list. Maps use `java.util.Map` with `Integer` keys (`{int32}`) or
`String` keys (`{string}`). Lists use `java.util.List`. Any implementation can be sent, such as `HashMap` or
`ArrayList`. Containers of declared types cannot contain other containers; for example `string{list}{list}` is not
valid.

**Scalar numbers, scalar pods, and scalar namedarrays are stored in containers as one-element arrays.** The generated
code uses the array type as the container element type:

| Robot Raconteur Type | Java Type |
| ---                  | ---       |
| `double{list}`       | `List<double[]>` |
| `double[]{list}`     | `List<double[]>` |
| `double{int32}`      | `Map<Integer,double[]>` |
| `uint32{string}`     | `Map<String,UnsignedInts>` |
| `bool{list}`         | `List<boolean[]>` |
| `double[*]{int32}`   | `Map<Integer,MultiDimArray>` |
| `string{int32}`      | `Map<Integer,String>` |
| `MyStruct{list}`     | `List<MyStruct>` |
| `MyPod{list}`        | `List<MyPod[]>` |

```java
Map<Integer, double[]> m = new HashMap<Integer, double[]>();
m.put(1, new double[] {1.5});
m.put(5, new double[] {2.5});

List<String> l = new ArrayList<String>();
l.add("Hello");
```

## Varvalue Type

`varvalue` is a "wildcard" type that can hold any value type. In Java it is `Object`. Use `instanceof` to find out
which type was received, and cast it:

```java
Object a = c.get_a();
if (a instanceof double[])
{
    double[] a_double = (double[])a;
    // Use a_double
}
else if (a instanceof String)
{
    String a_string = (String)a;
    // Use a_string
}
else
{
    throw new IllegalStateException("Unexpected varvalue type");
}
```

Numbers received in a `varvalue` are returned as Java arrays, for example `int[]` or `double[]`, even when a single
number was sent. `varvalue` may also be used with containers:

| Robot Raconteur Type | Java Type |
| ---                  | ---       |
| `varvalue`           | `Object` |
| `varvalue{list}`     | `List<Object>` |
| `varvalue{int32}`    | `Map<Integer,Object>` |
| `varvalue{string}`   | `Map<String,Object>` |

Containers sent as a `varvalue` may contain other containers. Structures, pods, and namedarrays sent as a
`varvalue` must have their service type registered on both nodes.
