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

// WrappedJsonCodec: RobotRaconteur::JsonCodec, which encodes and decodes packed values and messages
// as JSON
//
// Values are passed as MessageElement. Each language wrapper has a JsonCodec class that holds a
// WrappedJsonCodec and packs and unpacks values with the wrapper's own packer, as the C++ template
// overloads of JsonCodec do with the node. The stream overloads and the template overloads are not
// wrapped. DecodeDocument returns the element and the type together as WrappedJsonDecodedDocument,
// in place of the std::string& out parameter.
//
// Requires Message.i, ServiceDefinition.i, RobotRaconteurNode.i and boost_string_ref.i.

%{
#include <RobotRaconteur/Json.h>
%}

// No RR_RELEASE_GIL() or RR_KEEP_GIL() here: %thread and %nothread are global, and changing them
// changes how SWIG emits the director upcalls of the whole module

// The language wrappers provide JsonCodec, which wraps WrappedJsonCodec and packs and unpacks
// values, as Pipe wraps WrappedPipeClient
// JsonText: the JSON text returned by the codec, a std::string of UTF-8. Python and Go use the
// std::string typemaps. C# and Java take it as UTF-8 bytes: their default string typemaps use the
// ANSI code page (C# on Windows) or modified UTF-8 (Java).
%{
namespace RobotRaconteur
{
typedef std::string JsonText;
}
%}
namespace RobotRaconteur
{
typedef std::string JsonText;
}

#if defined(SWIGCSHARP)

%{
extern "C" SWIGEXPORT int SWIGSTDCALL RobotRaconteur_JsonTextSize(void* p)
{
    return static_cast<int>(static_cast<std::string*>(p)->size());
}
extern "C" SWIGEXPORT void SWIGSTDCALL RobotRaconteur_JsonTextCopy(void* p, unsigned char* buf)
{
    std::string* s = static_cast<std::string*>(p);
    if (!s->empty())
        memcpy(buf, s->data(), s->size());
}
extern "C" SWIGEXPORT void SWIGSTDCALL RobotRaconteur_JsonTextDelete(void* p) { delete static_cast<std::string*>(p); }
%}

%pragma(csharp) imclasscode=%{
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_JsonTextSize")]
  private static extern int JsonTextSize(global::System.IntPtr p);
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_JsonTextCopy")]
  private static extern void JsonTextCopy(global::System.IntPtr p, byte[] buf);
  [global::System.Runtime.InteropServices.DllImport("$dllimport", EntryPoint="RobotRaconteur_JsonTextDelete")]
  private static extern void JsonTextDelete(global::System.IntPtr p);

  // Takes the std::string returned as JsonText, and frees it
  public static string JsonTextToString(global::System.IntPtr p) {
    if (p == global::System.IntPtr.Zero) return null;
    try {
      byte[] buf = new byte[JsonTextSize(p)];
      if (buf.Length > 0) JsonTextCopy(p, buf);
      return global::System.Text.Encoding.UTF8.GetString(buf);
    } finally {
      JsonTextDelete(p);
    }
  }
%}

%typemap(ctype) RobotRaconteur::JsonText "void *"
%typemap(imtype) RobotRaconteur::JsonText "global::System.IntPtr"
%typemap(cstype) RobotRaconteur::JsonText "string"
%typemap(out) RobotRaconteur::JsonText %{ $result = new std::string($1); %}
%typemap(csout, excode=SWIGEXCODE) RobotRaconteur::JsonText {
    string ret = $imclassname.JsonTextToString($imcall);$excode
    return ret;
  }

#elif defined(SWIGJAVA)

%typemap(jni) RobotRaconteur::JsonText "jbyteArray"
%typemap(jtype) RobotRaconteur::JsonText "byte[]"
%typemap(jstype) RobotRaconteur::JsonText "String"
%typemap(out) RobotRaconteur::JsonText
%{ $result = jenv->NewByteArray(static_cast<jsize>($1.size()));
   if ($result && !$1.empty())
     jenv->SetByteArrayRegion($result, 0, static_cast<jsize>($1.size()), reinterpret_cast<const jbyte*>($1.data())); %}
%typemap(javaout) RobotRaconteur::JsonText {
    return new String($jnicall, java.nio.charset.StandardCharsets.UTF_8);
  }

#endif

%rename(WrappedJsonCodec) RobotRaconteur::JsonCodec;
%rename(WrappedJsonDecodedDocument) RobotRaconteur::JsonDecodedDocument;

%inline
%{
namespace RobotRaconteur
{
/** @brief A value decoded from a JSON document, and its type from the document root `$type` */
struct JsonDecodedDocument
{
    boost::intrusive_ptr<RobotRaconteur::MessageElement> value;
    std::string type;
};
} // namespace RobotRaconteur
%}

namespace RobotRaconteur
{

class JsonCodec
{
  public:
    JsonCodec();
    JsonCodec(const boost::shared_ptr<RobotRaconteur::RobotRaconteurNode>& node);
    ~JsonCodec();

    void AddServiceDefinition(const boost::shared_ptr<RobotRaconteur::ServiceDefinition>& def);
    void AddServiceDefinitions(const std::vector<boost::shared_ptr<RobotRaconteur::ServiceDefinition> >& defs);

    void SetUseBase64(bool use_base64);
    bool GetUseBase64() const;
    void SetBase64ArrayLengthThreshold(int32_t threshold);
    int32_t GetBase64ArrayLengthThreshold() const;
    void SetIndent(int32_t indent);
    int32_t GetIndent() const;
    void SetEmbedServiceDefinitions(bool embed);
    bool GetEmbedServiceDefinitions() const;

    RobotRaconteur::JsonText EncodeDocument(const boost::intrusive_ptr<RobotRaconteur::MessageElement>& el, boost::string_ref type);
    RobotRaconteur::JsonText EncodeValue(const boost::intrusive_ptr<RobotRaconteur::MessageElement>& el, boost::string_ref type);
    boost::intrusive_ptr<RobotRaconteur::MessageElement> DecodeValue(boost::string_ref json, boost::string_ref type,
                                                                     boost::string_ref element_name = "value");

    RobotRaconteur::JsonText EncodeMessage(const boost::intrusive_ptr<RobotRaconteur::Message>& m);
    RobotRaconteur::JsonText EncodeMessageEntry(const boost::intrusive_ptr<RobotRaconteur::MessageEntry>& m);
    RobotRaconteur::JsonText EncodeMessageElement(const boost::intrusive_ptr<RobotRaconteur::MessageElement>& m);
    boost::intrusive_ptr<RobotRaconteur::Message> DecodeMessage(boost::string_ref json);
    boost::intrusive_ptr<RobotRaconteur::MessageEntry> DecodeMessageEntry(boost::string_ref json);
    boost::intrusive_ptr<RobotRaconteur::MessageElement> DecodeMessageElement(boost::string_ref json);

    %extend
    {
        /** @brief Decode a JSON document to a value and its type */
        RobotRaconteur::JsonDecodedDocument DecodeDocument(boost::string_ref json,
                                                           boost::string_ref element_name = "value")
        {
            RobotRaconteur::JsonDecodedDocument ret;
            ret.value = $self->DecodeDocument(json, ret.type, element_name);
            return ret;
        }
    }
};

} // namespace RobotRaconteur
