namespace RobotRaconteur
{

%typemap("javacode") TimeSpec
%{

// operator== is renamed to equals(TimeSpec), an overload; override equals(Object) and hashCode so that equal
// TimeSpec values compare equal through Object references and work as keys in hash maps and sets
@Override public boolean equals(Object o)
{
	if (!(o instanceof TimeSpec)) return false;
	return equals((TimeSpec)o);
}

@Override public int hashCode()
{
	return 31 * Long.hashCode(getSeconds()) + getNanoseconds();
}
%}

class TimeSpec
{
public:
	int64_t seconds;
	int32_t nanoseconds;

	TimeSpec();

	TimeSpec(int64_t seconds, int32_t nanoseconds);

public:

    %rename(equals) operator==;
    %rename(ne) operator!=;
    %rename(sub) operator-;
    %rename(add) operator+;
    %rename(gt) operator>;
    %rename(lt) operator<;
    %rename(ge) operator>=;
    %rename(le) operator<=;

	bool operator == (const TimeSpec &t2);

	bool operator != (const TimeSpec &t2);

	TimeSpec operator - (const TimeSpec &t2);

	TimeSpec operator + (const TimeSpec &t2);

	bool operator > (const TimeSpec &t2);

	bool operator >= (const TimeSpec &t2);

	bool operator < (const TimeSpec &t2);

	bool operator <= (const TimeSpec &t2);

public:

	void cleanup_nanosecs();

};

}
