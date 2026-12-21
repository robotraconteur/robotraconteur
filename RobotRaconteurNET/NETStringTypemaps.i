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

// C# typemaps for UTF-8 strings: boost::string_ref parameters (SWIG/boost_string_ref.i) and
// RobotRaconteur::Utf8String return values (SWIG/Utf8String.i)
//
// Strings cross as UTF-8 bytes. The default C# string marshaling uses the ANSI code page on
// Windows. Include before DataTypes.i and Message.i.

// boost::string_ref: UTF-8 bytes with a terminating NUL
%typemap(ctype) boost::string_ref, const boost::string_ref& "const char *"
%typemap(imtype) boost::string_ref, const boost::string_ref& "byte[]"
%typemap(cstype) boost::string_ref, const boost::string_ref& "string"
%typemap(csin) boost::string_ref, const boost::string_ref&
    "($csinput == null ? null : global::System.Text.Encoding.UTF8.GetBytes($csinput + \"\\0\"))"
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

// RobotRaconteur::Utf8String: the returned std::string is copied out as UTF-8 bytes and freed

%{
extern "C" SWIGEXPORT int SWIGSTDCALL RobotRaconteur_Utf8StringSize(void* p)
{
    return static_cast<int>(static_cast<std::string*>(p)->size());
}
extern "C" SWIGEXPORT void SWIGSTDCALL RobotRaconteur_Utf8StringCopy(void* p, unsigned char* buf)
{
    std::string* s = static_cast<std::string*>(p);
    if (!s->empty())
        memcpy(buf, s->data(), s->size());
}
extern "C" SWIGEXPORT void SWIGSTDCALL RobotRaconteur_Utf8StringDelete(void* p) { delete static_cast<std::string*>(p); }
%}

%pragma(csharp) imclasscode=%{
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_Utf8StringSize")]
  private static extern int Utf8StringSize(global::System.IntPtr p);
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_Utf8StringCopy")]
  private static extern void Utf8StringCopy(global::System.IntPtr p, byte[] buf);
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_Utf8StringDelete")]
  private static extern void Utf8StringDelete(global::System.IntPtr p);

  // Takes the std::string returned as Utf8String, and frees it
  public static string Utf8StringToString(global::System.IntPtr p) {
    if (p == global::System.IntPtr.Zero) return null;
    try {
      byte[] buf = new byte[Utf8StringSize(p)];
      if (buf.Length > 0) Utf8StringCopy(p, buf);
      return global::System.Text.Encoding.UTF8.GetString(buf);
    } finally {
      Utf8StringDelete(p);
    }
  }
%}

%typemap(ctype) RobotRaconteur::Utf8String "void *"
%typemap(imtype) RobotRaconteur::Utf8String "global::System.IntPtr"
%typemap(cstype) RobotRaconteur::Utf8String "string"
%typemap(out) RobotRaconteur::Utf8String %{ $result = new std::string($1); %}
%typemap(csout, excode=SWIGEXCODE) RobotRaconteur::Utf8String {
    string ret = $imclassname.Utf8StringToString($imcall);$excode
    return ret;
  }
