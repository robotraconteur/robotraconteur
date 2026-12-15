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

// RobotRaconteur::Utf8String: a std::string return value that holds UTF-8 text
//
// Python and Go use the std::string typemaps, which already treat the text as UTF-8. C# and Java
// take it as UTF-8 bytes: their default std::string typemaps decode with the ANSI code page (C# on
// Windows) or as modified UTF-8 (Java, which cannot read characters outside the BMP). Pass UTF-8
// text in as boost::string_ref (boost_string_ref.i), which has the matching input typemaps.

%{
namespace RobotRaconteur
{
typedef std::string Utf8String;
}
%}
namespace RobotRaconteur
{
typedef std::string Utf8String;
}

#if defined(SWIGCSHARP)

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

#elif defined(SWIGJAVA)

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

#endif
