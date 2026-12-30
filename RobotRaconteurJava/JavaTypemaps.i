//Typemap

%typemap(out) boost::posix_time::ptime {
	{
		TimeSpec timespec_result1 = RobotRaconteur::ptimeToTimeSpec($1);
		*(RobotRaconteur::TimeSpec **)&$result = new RobotRaconteur::TimeSpec((const RobotRaconteur::TimeSpec &)timespec_result1);
	}
}

%typemap(in) boost::posix_time::ptime {
	{
		TimeSpec* temp_ptime = *(RobotRaconteur::TimeSpec **)&$input;
		if (!temp_ptime)
		{
			SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "Attempt to dereference null TimeSpec");
			return $null;
		}
		$1 = TimeSpecToPTime(*temp_ptime);
	}
}

%typemap(jstype) boost::posix_time::ptime "com.robotraconteur.TimeSpec";
%typemap(jni) boost::posix_time::ptime "jlong";
%typemap(jtype) boost::posix_time::ptime "long";

%typemap(javaout) boost::posix_time::ptime {
    return new TimeSpec($jnicall,true);
}

%typemap(javain) boost::posix_time::ptime "TimeSpec.getCPtr($javainput)"



%typemap(jstype) boost::posix_time::time_duration "int"
%typemap(jni) boost::posix_time::time_duration "jint"
%typemap(jtype) boost::posix_time::time_duration "int"

%typemap(out) boost::posix_time::time_duration {
	$result=(jint)$1.total_milliseconds();
}

%typemap(javaout) boost::posix_time::time_duration {
    int t= $jnicall;
    return t;
}

%typemap(jstype) const boost::posix_time::time_duration& "int"
%typemap(jni) const boost::posix_time::time_duration& "jint"
%typemap(jtype) const boost::posix_time::time_duration& "int"




%typemap(in) boost::posix_time::time_duration (boost::posix_time::time_duration tmpDur) {
	tmpDur=boost::posix_time::milliseconds($input);
	$1=&tmpDur;
}



%typemap(javain) boost::posix_time::time_duration "$javainput";


%typemap(in) const boost::posix_time::time_duration& = boost::posix_time::time_duration;
%typemap(javain) const boost::posix_time::time_duration& = boost::posix_time::time_duration;

%define %rr_intrusive_ptr( TYPE )
%intrusive_ptr( TYPE );

%typemap(directorin,descriptor="L$packagepath/$typemap(jstype, TYPE);") SWIG_SHARED_PTR_QNAMESPACE::intrusive_ptr< TYPE >
%{
//$input = $1 ? new SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE >($1) : 0;
  if ($1) {
    intrusive_ptr_add_ref($1.get());
    *(SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE > **)&$input = new SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE >($1.get(), SWIG_intrusive_deleter< TYPE >());
  } else {
    *(SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE > **)&$input = 0;
  }
%}

%typemap(directorout) SWIG_SHARED_PTR_QNAMESPACE::intrusive_ptr< TYPE > (SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE > * smartarg)
%{
//if ($input) {
//    SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< CONST TYPE > *smartarg = (SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< CONST TYPE > *)$input;
//    $result = *smartarg;
//  }
  smartarg = *(SWIG_SHARED_PTR_QNAMESPACE::shared_ptr< TYPE >**)&$input;
  if (smartarg) {
    $result = SWIG_INTRUSIVE_PTR_QNAMESPACE::intrusive_ptr< TYPE >(smartarg->get(), true);
  }

%}

%typemap(javadirectorout) SWIG_SHARED_PTR_QNAMESPACE::intrusive_ptr< TYPE > "$typemap(jstype, TYPE).getCPtr($javacall)"
%typemap(javadirectorin) SWIG_SHARED_PTR_QNAMESPACE::intrusive_ptr<  TYPE > "($jniinput == 0) ? null : new $typemap(jstype, TYPE)($jniinput, true)"


%enddef

// By default a director upcall returns the native pointer of the returned Java object. Nothing keeps the object reachable
// then, and it could be finalized before the C++ director copies the value. Return the Java object instead, so the JNI
// local reference keeps it alive until the copy is done.
%{
// Native pointer of a Java proxy object, from its static getCPtr() method
template <typename T>
static T* DirectorReturnCPtr(JNIEnv* jenv, jobject obj, const char* sig)
{
    if (!obj)
        return NULL;
    jclass cls = jenv->GetObjectClass(obj);
    jmethodID mid = jenv->GetStaticMethodID(cls, "getCPtr", sig);
    jlong ptr = mid ? jenv->CallStaticLongMethod(cls, mid, obj) : 0;
    jenv->DeleteLocalRef(cls);
    return *(T**)&ptr;
}

template <typename T>
static void DirectorReturnCopy(JNIEnv* jenv, jobject obj, const char* sig, boost::intrusive_ptr<T>& result)
{
    boost::shared_ptr<T>* ptr = DirectorReturnCPtr<boost::shared_ptr<T> >(jenv, obj, sig);
    if (ptr)
        result = boost::intrusive_ptr<T>(ptr->get(), true);
}

template <typename T>
static void DirectorReturnCopy(JNIEnv* jenv, jobject obj, const char* sig, boost::shared_ptr<T>& result)
{
    boost::shared_ptr<T>* ptr = DirectorReturnCPtr<boost::shared_ptr<T> >(jenv, obj, sig);
    if (ptr)
        result = *ptr;
}

template <typename T>
static void DirectorReturnCopy(JNIEnv* jenv, jobject obj, const char* sig, std::vector<T>& result)
{
    std::vector<T>* ptr = DirectorReturnCPtr<std::vector<T> >(jenv, obj, sig);
    if (ptr)
        result = *ptr;
    else if (!jenv->ExceptionCheck())
        SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "Unexpected null return from director method");
}
%}

// cSpell: ignore Lcom

// The native wrapper of the C++ method shares the jni and jtype typemaps. It would only call back into Java, so it
// throws instead of returning a value.
%define RR_JAVA_DIRECTOR_RETURN_OBJECT(CTYPE, METHOD, JCLASS)
%typemap(jni) CTYPE METHOD "jobject"
%typemap(jtype) CTYPE METHOD #JCLASS
%typemap(directorin,descriptor="Lcom/robotraconteur/" #JCLASS ";") CTYPE METHOD ""
%typemap(javadirectorout) CTYPE METHOD "$javacall"
%typemap(directorout) CTYPE METHOD
%{
  DirectorReturnCopy(jenv, $input, "(Lcom/robotraconteur/" #JCLASS ";)J", $result);
  if ($input) jenv->DeleteLocalRef($input);
%}
%typemap(out) CTYPE METHOD
%{
  SWIG_JavaThrowException(jenv, SWIG_JavaDirectorPureVirtual, "Attempted to invoke pure virtual method " #METHOD);
%}
%typemap(javaout) CTYPE METHOD { return $jnicall; }
%enddef

RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElement >, RobotRaconteur::WrappedServiceStubDirector::CallbackCall, MessageElement)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElement >, RobotRaconteur::WrappedGeneratorServerDirector::Next, MessageElement)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElement >, RobotRaconteur::WrappedServiceSkelDirector::CallGetProperty, MessageElement)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElement >, RobotRaconteur::WrappedServiceSkelDirector::CallFunction, MessageElement)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElement >, RobotRaconteur::WrappedWireServerPeekValueDirector::PeekValue, MessageElement)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedPodArrayMemoryClientBuffer::PackWriteRequest, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedPodMultiDimArrayMemoryClientBuffer::PackWriteRequest, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedNamedArrayMemoryClientBuffer::PackWriteRequest, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedNamedMultiDimArrayMemoryClientBuffer::PackWriteRequest, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedPodArrayMemoryDirector::Read, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedPodMultiDimArrayMemoryDirector::Read, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedNamedArrayMemoryDirector::Read, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::intrusive_ptr< RobotRaconteur::MessageElementNestedElementList >, RobotRaconteur::WrappedNamedMultiDimArrayMemoryDirector::Read, MessageElementNestedElementList)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::shared_ptr< RobotRaconteur::WrappedRRObject >, RobotRaconteur::WrappedServiceSkelDirector::GetSubObj, WrappedRRObject)
RR_JAVA_DIRECTOR_RETURN_OBJECT(boost::shared_ptr< RobotRaconteur::AuthenticatedUser >, RobotRaconteur::WrappedUserAuthenticatorDirector::AuthenticateUser, AuthenticatedUser)
RR_JAVA_DIRECTOR_RETURN_OBJECT(std::vector<uint64_t>, RobotRaconteur::WrappedMultiDimArrayMemoryDirector::Dimensions, vector_uint64_t)
RR_JAVA_DIRECTOR_RETURN_OBJECT(std::vector<uint64_t>, RobotRaconteur::WrappedPodMultiDimArrayMemoryDirector::Dimensions, vector_uint64_t)
RR_JAVA_DIRECTOR_RETURN_OBJECT(std::vector<uint64_t>, RobotRaconteur::WrappedNamedMultiDimArrayMemoryDirector::Dimensions, vector_uint64_t)

namespace RobotRaconteur
{
	%naturalvar MessageStringPtr;
	class MessageStringPtr;

	%apply std::string { RobotRaconteur::MessageStringPtr }
	%apply const std::string& { const RobotRaconteur::MessageStringPtr& }

	%typemap(in, canthrow=1) MessageStringPtr
	%{ if (!$input) {
		SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
		return $null;
	}
	const char *$1_pstr = (const char *)jenv->GetStringUTFChars($input, 0);
    if (!$1_pstr) return $null;
    $1.assign($1_pstr);
    jenv->ReleaseStringUTFChars($input, $1_pstr); %}
	%typemap(out) MessageStringPtr  %{ std::string temp_ret1 = $1.str().to_string(); $result = jenv->NewStringUTF(temp_ret1.c_str()); %}
	%typemap(in, canthrow=1) const MessageStringPtr &
	%{ if (!$input) {
		SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
		return $null;
	}
	const char *$1_pstr = (const char *)jenv->GetStringUTFChars($input, 0);
    if (!$1_pstr) return $null;
	$*1_ltype $1_str($1_pstr,false);
	$1 = &$1_str;
	jenv->ReleaseStringUTFChars($input, $1_pstr); %}
	%typemap(out) const MessageStringPtr&  %{ std::string temp_ret1 = $1->str().to_string(); $result = jenv->NewStringUTF(temp_ret1.c_str()); %}

}

%{
#include <boost/filesystem/path.hpp>
%}

namespace boost
{
namespace filesystem
{

%rename(FilesystemPath) path;
class path
{
public:

path(const std::string& s);
std::string string();

};
}
}
