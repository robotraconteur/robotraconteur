# Java Constants and Enums

Service definitions may contain constants and enums. Constants may be numbers, numeric arrays, or strings, and may be
declared at the service definition level or inside objects, structures, pods, and namedarrays. Enums are declared at
the service definition level. See
[Service Definitions](https://robotraconteur.github.io/robotraconteur/doc/core/latest/cpp/service_definition.html).

An example service definition with constants and an enum:

```
service example.constants_example1

stdver 0.10

constant uint32 myconst 0xFB
constant double[] myarray {10.3, 584.9, 594}
constant string mystring "Hello world!"

enum myenum
    value1 = -1,
    value2 = 0xF1,
    value3,
    value4
end

object MyObject
    constant double DRIVE_STRAIGHT 32.767
    property double my_property
end
```

`RobotRaconteurGen` generates the Java code. See [Thunk Source Generation](java_thunk_generation.html).

## Constants

The constants are placed in a class named with the service definition name, with each `.` replaced by `__`, and
`Constants` appended. For the example above the class is `example__constants_example1Constants` in package
`example.constants_example1`. Constants declared inside an object or value type are placed in a nested static class
with the same name as the object or type.

The generated code is (simplified):

```java
package example.constants_example1;

class example__constants_example1Constants
{
    public static final UnsignedInt myconst=new UnsignedInt((int)0xFBL);
    public static final double[] myarray={10.3, 584.9, 594};
    public static final String mystring="Hello world!";
    public static class MyObject
    {
    public static final double DRIVE_STRAIGHT=32.767;
    }
}
```

The constants use the Java types described in [Value Types](java_value_types.html). Unsigned constants use the
unsigned classes, for example [UnsignedInt](../UnsignedInt.html), and unsigned array constants are arrays of them,
for example `UnsignedInt[]`. `single` constants are `float` and `int64` constants are `long`.

```java
double[] a = example__constants_example1Constants.myarray;
double d = example__constants_example1Constants.MyObject.DRIVE_STRAIGHT;
int c = example__constants_example1Constants.myconst.value;
```

**The generated constants class is not declared `public`, so it can only be used by code in the same package as the
generated code.** Code in other packages must copy the values it needs, or be placed in the generated package. (The
test program `GenConstantsTest` in the repository is placed in the generated package for this reason.)

## Enums

Each enum is generated as a public Java `enum` in its own file, for example `example/constants_example1/myenum.java`.
Each enum constant stores its integer value:

```java
package example.constants_example1;

public enum myenum
{
    value1(-1),
    value2(241),
    value3(242),
    value4(243);
    // ...
    public int getValue() { return value; }
    public static myenum intToEnum(int value) { /* ... */ }
};
```

`getValue()` returns the integer value of an enum constant, and the static `intToEnum(int)` returns the constant for
an integer value, throwing `IllegalArgumentException` if there is no match.

Members that use an enum type use the generated Java enum directly. For example, for a member declared as
`property myenum my_enum_property`:

```java
c.set_my_enum_property(myenum.value2);
myenum e = c.get_my_enum_property();
```

Enums are often used as bit flags stored in an integer field. The iRobot Create example combines the values with
`getValue()`:

```java
int state_flags = 0;
state_flags |= CreateStateFlags.bump_right.getValue();
state_flags |= CreateStateFlags.bump_left.getValue();
ret.create_state_flags = new UnsignedInt(state_flags);
```
