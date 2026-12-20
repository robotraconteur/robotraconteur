%rename(_doGet) std::vector<boost::shared_ptr<RobotRaconteur::MemberDefinition> >::doGet;

%typemap(javainterfaces) RobotRaconteur::RobotRaconteurVersion  "java.lang.Comparable<RobotRaconteurVersion>";

%typemap("javacode") RobotRaconteur::RobotRaconteurVersion %{

/**
 * Compares this version to another object for equality.
 *
 * @param o the object to compare
 * @return {@code true} if {@code o} is a {@code RobotRaconteurVersion} with the same version
 *     number, otherwise {@code false}
 */
public boolean equals(Object o)
{
	if (o instanceof RobotRaconteurVersion)
	{
		return RobotRaconteurJava.RobotRaconteurVersion_eq(this, (RobotRaconteurVersion)o);
	}
	return false;
}

/**
 * Compares this version to another version.
 *
 * @param o the version to compare to
 * @return a negative number, zero or a positive number if this version is less than, equal to or
 *     greater than {@code o}
 */
public int compareTo(RobotRaconteurVersion o)
{
	if (RobotRaconteurJava.RobotRaconteurVersion_eq(this,o)) return 0;
	if (RobotRaconteurJava.RobotRaconteurVersion_lt(this,o)) return -1;
	if (RobotRaconteurJava.RobotRaconteurVersion_gt(this,o)) return 1;
	throw new IllegalArgumentException("");
}

%}

%typemap("javacode") std::vector<boost::shared_ptr<RobotRaconteur::MemberDefinition> >
%{
/**
 * Returns the member definition at the specified index, cast to its specific type.
 *
 * <p>The returned object is a {@link PropertyDefinition}, {@link FunctionDefinition},
 * {@link EventDefinition}, {@link ObjRefDefinition}, {@link PipeDefinition},
 * {@link CallbackDefinition}, {@link WireDefinition} or {@link MemoryDefinition}.</p>
 *
 * @param i the index of the member definition
 * @return the member definition
 */
public MemberDefinition doGet(int i)
{
	return MemberDefinitionUtil.swigCast(_doGet(i));
}
%}

%typemap("javacode") MemberDefinitionUtil %{

/**
 * Casts a member definition to its specific type.
 *
 * <p>Returns the definition as a {@link PropertyDefinition}, {@link FunctionDefinition},
 * {@link EventDefinition}, {@link ObjRefDefinition}, {@link PipeDefinition},
 * {@link CallbackDefinition}, {@link WireDefinition} or {@link MemoryDefinition}.</p>
 *
 * @param i the member definition to cast
 * @return the member definition, as an instance of its specific type
 * @throws RuntimeException if the member definition type is not valid
 */
public static MemberDefinition swigCast(MemberDefinition i)
{
	MemberDefinition o=null;
	o=toProperty(i);
	if (o!=null) return (PropertyDefinition)o;
	o=toFunction(i);
	if (o!=null) return (FunctionDefinition)o;
	o=toEvent(i);
	if (o!=null) return (EventDefinition)o;
	o=toObjRef(i);
	if (o!=null) return (ObjRefDefinition)o;
	o=toPipe(i);
	if (o!=null) return (PipeDefinition)o;
	o=toCallback(i);
	if (o!=null) return (CallbackDefinition)o;
	o=toWire(i);
	if (o!=null) return (WireDefinition)o;
	o=toMemory(i);
	if (o!=null) return (MemoryDefinition)o;
	throw new RuntimeException (new Exception("Invalid MemberDefinition"));

}

%}

%include "ServiceDefinition.i"
