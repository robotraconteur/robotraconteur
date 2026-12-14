// Copyright 2011-2026 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Typemaps for boost::string_ref and const boost::string_ref& parameters
//
// The parameters take a native string of the target language, as std::string does. The
// string is copied into a std::string that lives for the whole call, and the string_ref
// views that copy. Only input parameters are mapped: no wrapped function returns a string_ref.
//
// Include after <std_string.i>.

%{
#include <boost/utility/string_ref.hpp>
#include <string>
%}

namespace boost
{
class string_ref;
}

#if defined(SWIGPYTHON)

%typemap(in, fragment=SWIG_AsPtr_frag(std::string)) boost::string_ref (std::string temp)
{
    std::string* ptr = 0;
    int res = SWIG_AsPtr_std_string($input, &ptr);
    if (!SWIG_IsOK(res) || !ptr)
    {
        %argument_fail((ptr ? res : SWIG_TypeError), "$type", $symname, $argnum);
    }
    temp = *ptr;
    if (SWIG_IsNewObj(res))
        delete ptr;
    $1 = boost::string_ref(temp);
}

%typemap(in, fragment=SWIG_AsPtr_frag(std::string)) const boost::string_ref& (std::string temp, boost::string_ref temp_ref)
{
    std::string* ptr = 0;
    int res = SWIG_AsPtr_std_string($input, &ptr);
    if (!SWIG_IsOK(res) || !ptr)
    {
        %argument_fail((ptr ? res : SWIG_TypeError), "$type", $symname, $argnum);
    }
    temp = *ptr;
    if (SWIG_IsNewObj(res))
        delete ptr;
    temp_ref = boost::string_ref(temp);
    $1 = &temp_ref;
}

%typemap(typecheck, precedence=SWIG_TYPECHECK_STRING, fragment=SWIG_AsPtr_frag(std::string))
    boost::string_ref, const boost::string_ref&
{
    int res = SWIG_AsPtr_std_string($input, (std::string**)0);
    $1 = SWIG_CheckState(res);
}

#elif defined(SWIGCSHARP)

%typemap(ctype) boost::string_ref, const boost::string_ref& "const char *"
%typemap(imtype) boost::string_ref, const boost::string_ref& "string"
%typemap(cstype) boost::string_ref, const boost::string_ref& "string"
%typemap(csin) boost::string_ref, const boost::string_ref& "$csinput"
%typemap(typecheck) boost::string_ref, const boost::string_ref& = char *;

%typemap(in, canthrow=1) boost::string_ref (std::string temp)
%{ if (!$input) {
    SWIG_CSharpSetPendingExceptionArgument(SWIG_CSharpArgumentNullException, "null string", 0);
    return $null;
   }
   temp.assign($input);
   $1 = boost::string_ref(temp); %}

%typemap(in, canthrow=1) const boost::string_ref& (std::string temp, boost::string_ref temp_ref)
%{ if (!$input) {
    SWIG_CSharpSetPendingExceptionArgument(SWIG_CSharpArgumentNullException, "null string", 0);
    return $null;
   }
   temp.assign($input);
   temp_ref = boost::string_ref(temp);
   $1 = &temp_ref; %}

#elif defined(SWIGJAVA)

%typemap(jni) boost::string_ref, const boost::string_ref& "jstring"
%typemap(jtype) boost::string_ref, const boost::string_ref& "String"
%typemap(jstype) boost::string_ref, const boost::string_ref& "String"
%typemap(javain) boost::string_ref, const boost::string_ref& "$javainput"
%typemap(typecheck) boost::string_ref, const boost::string_ref& = char *;

%typemap(in) boost::string_ref (std::string temp)
%{ if(!$input) {
     SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
     return $null;
   }
   {
     const char *$1_pstr = (const char *)jenv->GetStringUTFChars($input, 0);
     if (!$1_pstr) return $null;
     temp.assign($1_pstr);
     jenv->ReleaseStringUTFChars($input, $1_pstr);
   }
   $1 = boost::string_ref(temp); %}

%typemap(in) const boost::string_ref& (std::string temp, boost::string_ref temp_ref)
%{ if(!$input) {
     SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
     return $null;
   }
   {
     const char *$1_pstr = (const char *)jenv->GetStringUTFChars($input, 0);
     if (!$1_pstr) return $null;
     temp.assign($1_pstr);
     jenv->ReleaseStringUTFChars($input, $1_pstr);
   }
   temp_ref = boost::string_ref(temp);
   $1 = &temp_ref; %}

#elif defined(SWIGGO)

%typemap(gotype) boost::string_ref, const boost::string_ref& "string"
%typemap(imtype) boost::string_ref, const boost::string_ref& "string"
%typemap(typecheck) boost::string_ref, const boost::string_ref& = char *;

%typemap(in) boost::string_ref (std::string temp)
%{
  temp.assign($input.p, $input.n);
  $1 = boost::string_ref(temp);
%}

%typemap(in) const boost::string_ref& (std::string temp, boost::string_ref temp_ref)
%{
  temp.assign($input.p, $input.n);
  temp_ref = boost::string_ref(temp);
  $1 = &temp_ref;
%}

#else
#warning "boost_string_ref.i: no boost::string_ref typemaps for this language"
#endif
