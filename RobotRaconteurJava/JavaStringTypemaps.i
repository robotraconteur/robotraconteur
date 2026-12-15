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

// Java typemaps for UTF-8 strings: boost::string_ref parameters (SWIG/boost_string_ref.i) and
// RobotRaconteur::Utf8String return values (SWIG/Utf8String.i)
//
// Strings cross as UTF-8 byte arrays. JNI GetStringUTFChars and NewStringUTF use modified
// UTF-8, which encodes characters outside the BMP as surrogate pairs. Include before DataTypes.i
// and Message.i.

// boost::string_ref
%typemap(jni) boost::string_ref, const boost::string_ref& "jbyteArray"
%typemap(jtype) boost::string_ref, const boost::string_ref& "byte[]"
%typemap(jstype) boost::string_ref, const boost::string_ref& "String"
%typemap(javain) boost::string_ref, const boost::string_ref&
    "($javainput == null ? null : $javainput.getBytes(java.nio.charset.StandardCharsets.UTF_8))"
%typemap(typecheck) boost::string_ref, const boost::string_ref& = char *;

%typemap(in) boost::string_ref (std::string temp)
%{ if(!$input) {
     SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
     return $null;
   }
   {
     jsize $1_n = jenv->GetArrayLength($input);
     temp.resize($1_n);
     if ($1_n > 0)
       jenv->GetByteArrayRegion($input, 0, $1_n, reinterpret_cast<jbyte*>(&temp[0]));
   }
   $1 = boost::string_ref(temp); %}

%typemap(in) const boost::string_ref& (std::string temp, boost::string_ref temp_ref)
%{ if(!$input) {
     SWIG_JavaThrowException(jenv, SWIG_JavaNullPointerException, "null string");
     return $null;
   }
   {
     jsize $1_n = jenv->GetArrayLength($input);
     temp.resize($1_n);
     if ($1_n > 0)
       jenv->GetByteArrayRegion($input, 0, $1_n, reinterpret_cast<jbyte*>(&temp[0]));
   }
   temp_ref = boost::string_ref(temp);
   $1 = &temp_ref; %}

// RobotRaconteur::Utf8String

%typemap(jni) RobotRaconteur::Utf8String "jbyteArray"
%typemap(jtype) RobotRaconteur::Utf8String "byte[]"
%typemap(jstype) RobotRaconteur::Utf8String "String"
%typemap(out) RobotRaconteur::Utf8String
%{ $result = jenv->NewByteArray(static_cast<jsize>($1.size()));
   if ($result && !$1.empty())
     jenv->SetByteArrayRegion($result, 0, static_cast<jsize>($1.size()), reinterpret_cast<const jbyte*>($1.data())); %}
%typemap(javaout) RobotRaconteur::Utf8String {
    return new String($jnicall, java.nio.charset.StandardCharsets.UTF_8);
  }
