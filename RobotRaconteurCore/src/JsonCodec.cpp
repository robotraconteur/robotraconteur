// Copyright 2011-2026 Wason Technology, LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Robot Raconteur JSON Encoding Standard and JSON Message Profile.
// Converts between JSON and MessageElement trees laid out as the packers of
// Robot Raconteur Core, the generated code, and the language bindings do.

#include "RobotRaconteur/Json.h"
#include "RobotRaconteur/RobotRaconteurNode.h"
#include "RobotRaconteur/ServiceFactory.h"
#include "RobotRaconteur/DataTypes.h"
#include "JsonParser_private.h"

#include <boost/array.hpp>
#include <boost/foreach.hpp>
#include <boost/algorithm/string.hpp>

#include <algorithm>
#include <cstring>
#include <istream>
#include <iterator>
#include <limits>
#include <map>
#include <ostream>
#include <set>
#include <sstream>

namespace RobotRaconteur
{
namespace detail
{
class JsonCodec_impl
{
  public:
    RR_SHARED_PTR<RobotRaconteurNode> node;
    std::vector<RR_SHARED_PTR<ServiceDefinition> > defs;
    bool use_b64;
    int32_t b64_array_length_threshold;
    int32_t indent;
    bool embed_defs;
    bool use_doc_defs;

    JsonCodec_impl() : use_b64(false), b64_array_length_threshold(-1), indent(-1), embed_defs(false), use_doc_defs(true)
    {}
};

namespace
{
using namespace RobotRaconteur::detail::json;

const char* const JSON_SCHEMA_URI = "https://robotraconteur.com/schemas/json/1.0/robotraconteur.schema.json";
const char* const JSON_SCHEMA_PREFIX = "https://robotraconteur.com/schemas/json/";
const char* const ROBDEF_KEY = "$robotraconteur-robdef";

typedef RR_INTRUSIVE_PTR<MessageElement> ElementPtr;
typedef RR_INTRUSIVE_PTR<MessageElementData> DataPtr;
typedef RR_INTRUSIVE_PTR<MessageElementNestedElementList> NestedPtr;
typedef std::vector<ElementPtr> ElementVec;

bool IsValidName(const std::string& s)
{
    // ^[a-zA-Z](?:\w*[a-zA-Z0-9])?$
    if (s.empty())
        return false;
    char c0 = s[0];
    if (!((c0 >= 'a' && c0 <= 'z') || (c0 >= 'A' && c0 <= 'Z')))
        return false;
    for (size_t i = 1; i < s.size(); i++)
    {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
            return false;
    }
    return s[s.size() - 1] != '_';
}

// The keywords of service definitions, which cannot be names
// NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
const char* const ServiceDefinitionKeywords[] = {
    "object",   "end",      "option",    "service",   "struct",   "import",   "implements", "field",  "property",
    "function", "event",    "objref",    "pipe",      "callback", "wire",     "memory",     "void",   "int8",
    "uint8",    "int16",    "uint16",    "int32",     "uint32",   "int64",    "uint64",     "single", "double",
    "string",   "varvalue", "varobject", "exception", "using",    "constant", "enum",       "pod",    "namedarray",
    "cdouble",  "csingle",  "bool",      "stdver",    NULL};

bool IsKeyword(const std::string& s)
{
    for (const char* const* k = ServiceDefinitionKeywords; *k; ++k)
    {
        if (s == *k)
            return true;
    }
    return false;
}

// The other names that service definitions reserve: "this", "self" and "Me", and names that start with "rr",
// "robotraconteur", "get_", "set_" or "async_" in any upper and lower case combination, as VerifyName() checks
bool IsReservedName(const std::string& s)
{
    if (s == "this" || s == "self" || s == "Me")
        return true;
    std::string lower = boost::to_lower_copy(s);
    return boost::starts_with(lower, "rr") || boost::starts_with(lower, "robotraconteur") ||
           boost::starts_with(lower, "get_") || boost::starts_with(lower, "set_") ||
           boost::starts_with(lower, "async_");
}

// A NAME of the service definition grammar: an identifier that is not a keyword or another reserved name
bool IsValidFieldName(const std::string& s) { return IsValidName(s) && !IsKeyword(s) && !IsReservedName(s); }

// Reads an identifier [a-zA-Z](?:[a-zA-Z0-9_]*[a-zA-Z0-9])? starting at i
bool ScanName(const std::string& s, size_t& i)
{
    size_t start = i;
    if (i >= s.size() || !((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z')))
        return false;
    i++;
    while (i < s.size() && ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') ||
                            (s[i] >= '0' && s[i] <= '9') || s[i] == '_'))
        i++;
    return s[i - 1] != '_' && i > start;
}

// Reads an array length or dimension: no leading zeros, greater than zero, at most 2^31-1
bool ScanLength(const std::string& s, size_t& i)
{
    if (i >= s.size() || s[i] < '1' || s[i] > '9')
        return false;
    uint64_t v = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9')
    {
        v = v * 10 + static_cast<uint64_t>(s[i] - '0');
        if (v > 0x7FFFFFFFULL)
            return false;
        i++;
    }
    return true;
}

// Checks the syntax of a type string: a VALUE_TYPE of the service definition grammar whose named
// types are QUALIFIED_NAMEs, as in the "typeString" pattern of the schema. Semantic checks, such as
// that the type is concrete, are made after parsing.
bool IsTypeStringSyntax(const std::string& s)
{
    size_t i = 0;
    size_t parts = 0;
    size_t base_end = 0;
    while (true)
    {
        if (!ScanName(s, i))
            return false;
        parts++;
        if (i < s.size() && s[i] == '.')
        {
            i++;
            continue;
        }
        break;
    }
    base_end = i;
    std::string base = s.substr(0, base_end);
    if (parts == 1)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const char* const primitives[] = {"double", "single", "int8",     "uint8",  "int16",   "uint16",
                                                 "int32",  "uint32", "int64",    "uint64", "cdouble", "csingle",
                                                 "bool",   "string", "varvalue", NULL};
        bool found = false;
        for (const char* const* p = primitives; *p; ++p)
        {
            if (base == *p)
            {
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }
    if (i < s.size() && s[i] == '[')
    {
        if (base == "string" || base == "varvalue")
            return false;
        i++;
        if (i < s.size() && s[i] == '*')
        {
            i++;
        }
        else if (i < s.size() && s[i] != ']')
        {
            if (!ScanLength(s, i))
                return false;
            if (i < s.size() && s[i] == '-')
            {
                i++;
            }
            else if (i < s.size() && s[i] == ',')
            {
                i++;
                if (i < s.size() && s[i] != ']')
                {
                    // Two or more dimensions, with no trailing comma
                    while (true)
                    {
                        if (!ScanLength(s, i))
                            return false;
                        if (i < s.size() && s[i] == ',')
                        {
                            i++;
                            continue;
                        }
                        break;
                    }
                }
            }
        }
        if (i >= s.size() || s[i] != ']')
            return false;
        i++;
    }
    if (i < s.size() && s[i] == '{')
    {
        std::string c = s.substr(i);
        if (c != "{list}" && c != "{int32}" && c != "{string}")
            return false;
        i = s.size();
    }
    return i == s.size();
}

bool IsEnvelopeKey(const std::string& k) { return !k.empty() && k[0] == '$'; }

bool IsEnvelope(const JsonValue& v)
{
    if (!v.is_object())
        return false;
    for (size_t i = 0; i < v.members.size(); i++)
    {
        if (IsEnvelopeKey(v.members[i].first))
            return true;
    }
    return false;
}

bool IsNumericType(DataTypes t)
{
    switch (t)
    {
    case DataTypes_double_t:
    case DataTypes_single_t:
    case DataTypes_int8_t:
    case DataTypes_uint8_t:
    case DataTypes_int16_t:
    case DataTypes_uint16_t:
    case DataTypes_int32_t:
    case DataTypes_uint32_t:
    case DataTypes_int64_t:
    case DataTypes_uint64_t:
    case DataTypes_cdouble_t:
    case DataTypes_csingle_t:
    case DataTypes_bool_t:
        return true;
    default:
        return false;
    }
}

bool IsNestedType(DataTypes t)
{
    switch (t)
    {
    case DataTypes_structure_t:
    case DataTypes_vector_t:
    case DataTypes_dictionary_t:
    case DataTypes_multidimarray_t:
    case DataTypes_list_t:
    case DataTypes_pod_t:
    case DataTypes_pod_array_t:
    case DataTypes_pod_multidimarray_t:
    case DataTypes_namedarray_array_t:
    case DataTypes_namedarray_multidimarray_t:
        return true;
    default:
        return false;
    }
}

std::string DataTypeName(DataTypes t)
{
    switch (t)
    {
    case DataTypes_double_t:
        return "double";
    case DataTypes_single_t:
        return "single";
    case DataTypes_int8_t:
        return "int8";
    case DataTypes_uint8_t:
        return "uint8";
    case DataTypes_int16_t:
        return "int16";
    case DataTypes_uint16_t:
        return "uint16";
    case DataTypes_int32_t:
        return "int32";
    case DataTypes_uint32_t:
        return "uint32";
    case DataTypes_int64_t:
        return "int64";
    case DataTypes_uint64_t:
        return "uint64";
    case DataTypes_string_t:
        return "string";
    case DataTypes_cdouble_t:
        return "cdouble";
    case DataTypes_csingle_t:
        return "csingle";
    case DataTypes_bool_t:
        return "bool";
    case DataTypes_varvalue_t:
        return "varvalue";
    default:
        throw InvalidArgumentException("Invalid data type for JSON type string");
    }
}

// Largest element count of an array or multidimarray, the range of a uint32 dimension
const uint64_t MaxElementCount = 0xFFFFFFFFULL;

// Multiplies count by dim, returning false instead if the product would exceed MaxElementCount
bool MultiplyElementCount(uint64_t& count, uint64_t dim)
{
    if (dim != 0 && count > MaxElementCount / dim)
        return false;
    count *= dim;
    return true;
}

// Path tracking for error messages
class JsonPath
{
  public:
    std::vector<std::string> parts;

    std::string str() const
    {
        if (parts.empty())
            return "/";
        std::string s;
        for (size_t i = 0; i < parts.size(); i++)
        {
            s += "/";
            s += parts[i];
        }
        return s;
    }
};

class PathGuard
{
  public:
    // An empty part is not added
    PathGuard(JsonPath& p, const std::string& part) : p(p), pushed(!part.empty())
    {
        if (pushed)
            p.parts.push_back(part);
    }
    PathGuard(JsonPath& p, size_t index) : p(p), pushed(true) { p.parts.push_back(FormatUnsigned(index)); }
    ~PathGuard()
    {
        if (pushed)
            p.parts.pop_back();
    }

  private:
    JsonPath& p;
    bool pushed;
    PathGuard(const PathGuard&);
    PathGuard& operator=(const PathGuard&);
};

// Envelope header written by WriteValue before the value
struct EnvelopeHeader
{
    const std::string* schema;
    const std::vector<std::string>* robdefs;
    const std::string* type;
    EnvelopeHeader() : schema(NULL), robdefs(NULL), type(NULL) {}
};

// Result of unwrapping a possible envelope
struct Unwrapped
{
    const JsonValue* plain;
    const JsonValue* b64;
    const JsonValue* type;
    // Set when $type states a 1-D array of another length than the declared 1-D array type. The
    // value must also meet this length.
    RR_SHARED_PTR<TypeDefinition> stated_array;
    Unwrapped() : plain(NULL), b64(NULL), type(NULL) {}
};

class JsonCodecContext
{
  public:
    JsonCodecContext(const JsonCodec_impl& impl) : impl(impl), input_size(std::numeric_limits<size_t>::max()) {}

    const JsonCodec_impl& impl;
    // Length of the JSON text being decoded. Every numeric element takes at least one character of it
    size_t input_size;
    // The node that the decoded value will be unpacked with, if it is not the node of the codec
    RR_SHARED_PTR<RobotRaconteurNode> unpack_node;
    std::vector<RR_SHARED_PTR<ServiceDefinition> > doc_defs;
    std::map<std::string, RR_SHARED_PTR<NamedTypeDefinition> > resolved;
    std::map<std::string, boost::tuple<DataTypes, size_t> > namedarray_info;
    std::vector<std::string> used_defs;
    JsonPath path;

    // Errors

    void Fail(const std::string& msg) const { throw InvalidArgumentException("JSON " + msg + " at " + path.str()); }

    // Element count of the fixed dimensions declared by a type. Definitions can be embedded in an untrusted document,
    // so the product is checked rather than left to wrap
    uint64_t DeclaredCount(const std::vector<int32_t>& dims) const
    {
        uint64_t count = 1;
        for (size_t i = 0; i < dims.size(); i++)
        {
            if (dims[i] < 0 || !MultiplyElementCount(count, static_cast<uint64_t>(dims[i])))
                Fail("array dimensions product exceeds 4294967295");
        }
        return count;
    }

    // Service definitions and types

    RR_SHARED_PTR<ServiceDefinition> TryFindServiceDef(const std::string& name) const
    {
        RR_SHARED_PTR<ServiceDefinition> d = TryFindByName(doc_defs, name);
        if (d)
            return d;
        return TryFindKnownServiceDef(name);
    }

    // A definition added to the codec or registered with the node
    RR_SHARED_PTR<ServiceDefinition> TryFindKnownServiceDef(const std::string& name) const
    {
        RR_SHARED_PTR<ServiceDefinition> d = TryFindByName(impl.defs, name);
        if (d)
            return d;
        if (impl.node)
        {
            try
            {
                if (impl.node->IsServiceTypeRegistered(name))
                {
                    return impl.node->GetServiceType(name)->ServiceDef();
                }
            }
            catch (std::exception&)
            {}
        }
        return RR_SHARED_PTR<ServiceDefinition>();
    }

    std::vector<RR_SHARED_PTR<ServiceDefinition> > AllDefs() const
    {
        std::vector<RR_SHARED_PTR<ServiceDefinition> > o = doc_defs;
        BOOST_FOREACH (const RR_SHARED_PTR<ServiceDefinition>& d, impl.defs)
        {
            if (!TryFindByName(o, d->Name))
                o.push_back(d);
        }
        // Add node definitions needed by imports
        if (impl.node)
        {
            for (size_t i = 0; i < o.size(); i++)
            {
                BOOST_FOREACH (const std::string& imp, o[i]->Imports)
                {
                    if (!TryFindByName(o, imp))
                    {
                        RR_SHARED_PTR<ServiceDefinition> d = TryFindServiceDef(imp);
                        if (d)
                            o.push_back(d);
                    }
                }
            }
        }
        return o;
    }

    void MarkUsed(const std::string& def_name)
    {
        if (std::find(used_defs.begin(), used_defs.end(), def_name) == used_defs.end())
            used_defs.push_back(def_name);
    }

    RR_SHARED_PTR<NamedTypeDefinition> FindNamedType(const std::string& qualified_name)
    {
        std::map<std::string, RR_SHARED_PTR<NamedTypeDefinition> >::iterator it = resolved.find(qualified_name);
        if (it != resolved.end())
            return it->second;

        if (qualified_name.find('.') == std::string::npos)
            Fail("type name \"" + qualified_name + "\" must be fully qualified");

        std::string def_name;
        std::string entry_name;
        {
            boost::tuple<boost::string_ref, boost::string_ref> s = SplitQualifiedName(qualified_name);
            def_name = s.get<0>().to_string();
            entry_name = s.get<1>().to_string();
        }

        RR_SHARED_PTR<ServiceDefinition> def = TryFindServiceDef(def_name);
        if (!def)
            throw ServiceDefinitionException("Service definition \"" + def_name + "\" not found for JSON type \"" +
                                             qualified_name + "\"");
        MarkUsed(def->Name);

        RR_SHARED_PTR<NamedTypeDefinition> o;
        RR_SHARED_PTR<ServiceEntryDefinition> e = TryFindByName(def->Structures, entry_name);
        if (!e)
            e = TryFindByName(def->Pods, entry_name);
        if (!e)
            e = TryFindByName(def->NamedArrays, entry_name);
        if (e)
        {
            o = e;
        }
        else
        {
            RR_SHARED_PTR<EnumDefinition> en = TryFindByName(def->Enums, entry_name);
            if (en)
            {
                o = en;
            }
            else if (TryFindByName(def->Objects, entry_name))
            {
                Fail("object type \"" + qualified_name + "\" cannot be encoded as JSON");
            }
            else
            {
                throw ServiceDefinitionException("Type \"" + qualified_name + "\" not found");
            }
        }
        resolved.insert(std::make_pair(qualified_name, o));
        return o;
    }

    std::string QualifyTypeName(const TypeDefinition& t) const
    {
        std::string name = t.TypeString;
        if (name.find('.') != std::string::npos)
            return name;
        RR_SHARED_PTR<MemberDefinition> m = t.member.lock();
        RR_SHARED_PTR<ServiceEntryDefinition> entry;
        RR_SHARED_PTR<ServiceDefinition> def;
        if (m)
            entry = m->ServiceEntry.lock();
        if (entry)
            def = entry->ServiceDefinition_.lock();
        if (!def)
            Fail("type name \"" + name + "\" must be fully qualified");
        BOOST_FOREACH (const RR_SHARED_PTR<UsingDefinition>& u, def->Using)
        {
            if (u->UnqualifiedName == name)
                return u->QualifiedName;
        }
        return def->Name + "." + name;
    }

    RR_SHARED_PTR<NamedTypeDefinition> Resolve(const TypeDefinition& t) { return FindNamedType(QualifyTypeName(t)); }

    boost::tuple<DataTypes, size_t> NamedArrayInfo(const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        std::string q = e->ResolveQualifiedName();
        std::map<std::string, boost::tuple<DataTypes, size_t> >::iterator it = namedarray_info.find(q);
        if (it != namedarray_info.end())
            return it->second;
        boost::tuple<DataTypes, size_t> info = GetNamedArrayElementTypeAndCount(e, AllDefs(), impl.node);
        namedarray_info.insert(std::make_pair(q, info));
        return info;
    }

    // Type strings

    RR_SHARED_PTR<TypeDefinition> ParseTypeString(const std::string& s) const
    {
        if (s.empty())
            Fail("type string is empty");
        for (size_t i = 0; i < s.size(); i++)
        {
            char c = s[i];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
                Fail("type string \"" + s + "\" must not contain whitespace");
        }
        if (s[0] == '$')
            Fail("type \"" + s + "\" is not a value type");
        if (!IsTypeStringSyntax(s))
            Fail("invalid type string \"" + s + "\"");
        RR_SHARED_PTR<TypeDefinition> t = RR_MAKE_SHARED<TypeDefinition>();
        try
        {
            t->FromString(s);
        }
        catch (std::exception&)
        {
            Fail("invalid type string \"" + s + "\"");
        }
        if (!t->Name.empty())
            Fail("invalid type string \"" + s + "\"");
        CheckConcreteType(*t, s);
        return t;
    }

    void CheckConcreteType(const TypeDefinition& t, const std::string& s) const
    {
        switch (t.Type)
        {
        case DataTypes_void_t:
        case DataTypes_object_t:
        case DataTypes_varobject_t:
            Fail("type \"" + s + "\" is not a value type");
            break;
        default:
            break;
        }
        if (t.ContainerType == DataTypes_ContainerTypes_generator)
            Fail("generator type \"" + s + "\" is not allowed");
        if (t.Type == DataTypes_varvalue_t && t.ContainerType == DataTypes_ContainerTypes_none)
            Fail("type \"varvalue\" is not concrete");
        if ((t.Type == DataTypes_string_t || t.Type == DataTypes_varvalue_t) &&
            t.ArrayType != DataTypes_ArrayTypes_none)
            Fail("type \"" + s + "\" cannot be an array");
        if (t.ArrayType != DataTypes_ArrayTypes_none)
        {
            bool unbounded = t.ArrayType == DataTypes_ArrayTypes_array && t.ArrayVarLength && !t.ArrayLength.empty() &&
                             t.ArrayLength[0] == 0;
            if (!unbounded)
            {
                for (size_t i = 0; i < t.ArrayLength.size(); i++)
                {
                    if (t.ArrayLength[i] <= 0)
                        Fail("type \"" + s + "\" has a zero array length");
                }
            }
        }
        if (t.Type == DataTypes_namedtype_t && t.TypeString.find('.') == std::string::npos)
            Fail("type name \"" + t.TypeString + "\" must be fully qualified");
    }

    std::string TypeToString(const TypeDefinition& t) const
    {
        std::string s;
        if (t.Type == DataTypes_namedtype_t)
            s = QualifyTypeName(t);
        else
            s = DataTypeName(t.Type);
        if (t.ArrayType == DataTypes_ArrayTypes_array)
        {
            if (!t.ArrayVarLength)
                s += "[" + FormatSigned(t.ArrayLength.at(0)) + "]";
            else if (t.ArrayLength.empty() || t.ArrayLength[0] == 0)
                s += "[]";
            else
                s += "[" + FormatSigned(t.ArrayLength[0]) + "-]";
        }
        else if (t.ArrayType == DataTypes_ArrayTypes_multidimarray)
        {
            if (t.ArrayVarLength || t.ArrayLength.empty())
            {
                s += "[*]";
            }
            else
            {
                s += "[";
                for (size_t i = 0; i < t.ArrayLength.size(); i++)
                {
                    if (i > 0)
                        s += ",";
                    s += FormatSigned(t.ArrayLength[i]);
                }
                if (t.ArrayLength.size() == 1)
                    s += ",";
                s += "]";
            }
        }
        switch (t.ContainerType)
        {
        case DataTypes_ContainerTypes_list:
            s += "{list}";
            break;
        case DataTypes_ContainerTypes_map_int32:
            s += "{int32}";
            break;
        case DataTypes_ContainerTypes_map_string:
            s += "{string}";
            break;
        default:
            break;
        }
        return s;
    }

    RR_SHARED_PTR<TypeDefinition> ItemType(const TypeDefinition& t)
    {
        RR_SHARED_PTR<TypeDefinition> t2 = t.Clone();
        t2->member = t.member;
        t2->ContainerType = DataTypes_ContainerTypes_none;
        return t2;
    }

    RR_SHARED_PTR<TypeDefinition> FlatArrayType(const TypeDefinition& t, bool var_length) const
    {
        RR_SHARED_PTR<TypeDefinition> t2 = t.Clone();
        t2->member = t.member;
        t2->ContainerType = DataTypes_ContainerTypes_none;
        t2->ArrayType = DataTypes_ArrayTypes_array;
        t2->ArrayLength.clear();
        if (var_length)
        {
            t2->ArrayVarLength = true;
            t2->ArrayLength.push_back(0);
        }
        else
        {
            t2->ArrayVarLength = false;
            const uint64_t count = DeclaredCount(t.ArrayLength);
            if (count > static_cast<uint64_t>(std::numeric_limits<int32_t>::max()))
                Fail("flattened array length exceeds 2147483647");
            t2->ArrayLength.push_back(static_cast<int32_t>(count));
        }
        return t2;
    }

    // Infer the type string of a varvalue from its packed form, as language bindings do
    RR_SHARED_PTR<TypeDefinition> InferVarValueType(const ElementPtr& el) const
    {
        DataPtr d = el->GetData();
        DataTypes dt = d ? d->GetTypeID() : DataTypes_void_t;
        RR_SHARED_PTR<TypeDefinition> t = RR_MAKE_SHARED<TypeDefinition>();
        if (IsNumericType(dt))
        {
            t->Type = dt;
            t->ArrayType = DataTypes_ArrayTypes_array;
            t->ArrayVarLength = true;
            t->ArrayLength.push_back(0);
            return t;
        }
        NestedPtr n;
        if (IsNestedType(dt))
            n = rr_cast<MessageElementNestedElementList>(d);
        switch (dt)
        {
        case DataTypes_string_t:
            t->Type = DataTypes_string_t;
            return t;
        case DataTypes_multidimarray_t: {
            ElementPtr a;
            if (!MessageElement::TryFindElement(n->Elements, "array", a) || !a->GetData())
                Fail("invalid multidimarray varvalue");
            t->Type = a->GetData()->GetTypeID();
            if (!IsNumericType(t->Type))
                Fail("invalid multidimarray varvalue");
            t->ArrayType = DataTypes_ArrayTypes_multidimarray;
            t->ArrayVarLength = true;
            return t;
        }
        case DataTypes_structure_t:
        case DataTypes_pod_array_t:
        case DataTypes_pod_multidimarray_t:
        case DataTypes_namedarray_array_t:
        case DataTypes_namedarray_multidimarray_t: {
            std::string tn = n->TypeName.str().to_string();
            if (tn.empty())
                tn = el->ElementTypeName.str().to_string();
            if (tn.empty())
                Fail("varvalue has no type name");
            t->Type = DataTypes_namedtype_t;
            t->TypeString = tn;
            if (dt == DataTypes_pod_array_t || dt == DataTypes_namedarray_array_t)
            {
                t->ArrayType = DataTypes_ArrayTypes_array;
                t->ArrayVarLength = true;
                t->ArrayLength.push_back(0);
            }
            else if (dt == DataTypes_pod_multidimarray_t || dt == DataTypes_namedarray_multidimarray_t)
            {
                t->ArrayType = DataTypes_ArrayTypes_multidimarray;
                t->ArrayVarLength = true;
            }
            return t;
        }
        case DataTypes_list_t:
            t->Type = DataTypes_varvalue_t;
            t->ContainerType = DataTypes_ContainerTypes_list;
            return t;
        case DataTypes_vector_t:
            t->Type = DataTypes_varvalue_t;
            t->ContainerType = DataTypes_ContainerTypes_map_int32;
            return t;
        case DataTypes_dictionary_t:
            t->Type = DataTypes_varvalue_t;
            t->ContainerType = DataTypes_ContainerTypes_map_string;
            return t;
        default:
            Fail("cannot encode varvalue with element type " + FormatSigned(static_cast<int64_t>(dt)));
            return t;
        }
    }

    // Elements

    static void SetTypeName(const ElementPtr& el)
    {
        DataPtr d = el->GetData();
        if (d && IsNestedType(d->GetTypeID()))
        {
            NestedPtr n = rr_cast<MessageElementNestedElementList>(d);
            el->ElementTypeName = n->TypeName;
        }
    }

    static ElementPtr MakeNamed(const std::string& name, const DataPtr& d)
    {
        ElementPtr el = CreateMessageElement(name, d);
        SetTypeName(el);
        return el;
    }

    static ElementPtr MakeNumbered(int32_t number, const DataPtr& d)
    {
        ElementPtr el = CreateMessageElement(number, d);
        SetTypeName(el);
        return el;
    }

    DataTypes ElementDataType(const ElementPtr& el) const
    {
        if (!el)
            Fail("element is null");
        DataPtr d = el->GetData();
        return d ? d->GetTypeID() : DataTypes_void_t;
    }

    NestedPtr GetNested(const ElementPtr& el, DataTypes expected) const
    {
        DataTypes dt = ElementDataType(el);
        if (dt != expected)
            Fail("expected element type " + FormatSigned(static_cast<int64_t>(expected)) + ", found " +
                 FormatSigned(static_cast<int64_t>(dt)));
        return rr_cast<MessageElementNestedElementList>(el->GetData());
    }

    RR_INTRUSIVE_PTR<RRBaseArray> GetArray(const ElementPtr& el, DataTypes expected) const
    {
        DataTypes dt = ElementDataType(el);
        if (dt != expected)
            Fail("expected " + DataTypeName(expected) + " data, found element type " +
                 FormatSigned(static_cast<int64_t>(dt)));
        return rr_cast<RRBaseArray>(el->GetData());
    }

    ElementPtr FindChild(const NestedPtr& n, const std::string& name, size_t hint) const
    {
        ElementVec& e = n->Elements;
        if (hint < e.size())
        {
            const ElementPtr& h = e[hint];
            if ((h->ElementFlags & MessageElementFlags_ELEMENT_NAME_STR) && h->ElementName == name)
                return h;
        }
        for (size_t i = 0; i < e.size(); i++)
        {
            if ((e[i]->ElementFlags & MessageElementFlags_ELEMENT_NAME_STR) && e[i]->ElementName == name)
                return e[i];
        }
        Fail("element \"" + name + "\" not found");
        return ElementPtr();
    }

    int32_t ElementNumber(const ElementPtr& el) const
    {
        int32_t n = 0;
        if (!MessageElement_GetElementNumber(el, n))
            Fail("element number expected");
        return n;
    }

    std::string ElementName(const ElementPtr& el) const
    {
        MessageStringPtr n;
        if (!MessageElement_GetElementName(el, n))
            Fail("element name expected");
        return n.str().to_string();
    }

    void CheckArrayLength(const TypeDefinition& t, size_t n) const
    {
        if (t.ArrayType != DataTypes_ArrayTypes_array)
            return;
        int32_t len = t.ArrayLength.empty() ? 0 : t.ArrayLength[0];
        if (!t.ArrayVarLength)
        {
            if (n != static_cast<size_t>(len))
                Fail("array length " + FormatUnsigned(n) + " does not match fixed length " + FormatSigned(len));
        }
        else if (len != 0 && n > static_cast<size_t>(len))
        {
            Fail("array length " + FormatUnsigned(n) + " exceeds maximum length " + FormatSigned(len));
        }
    }

    // Numbers: writing

    void WriteFloat(JsonWriter& w, double v, bool single)
    {
        if (v != v)
            w.value_string("NaN");
        else if (v == std::numeric_limits<double>::infinity())
            w.value_string("Infinity");
        else if (v == -std::numeric_limits<double>::infinity())
            w.value_string("-Infinity");
        else if (single)
            w.value_number_text(FormatSingle(static_cast<float>(v)));
        else
            w.value_number_text(FormatDouble(v));
    }

    void WriteNumber(JsonWriter& w, DataTypes t, const uint8_t* p)
    {
        switch (t)
        {
        case DataTypes_double_t: {
            double v = 0;
            std::memcpy(&v, p, sizeof(v));
            WriteFloat(w, v, false);
            break;
        }
        case DataTypes_single_t: {
            float v = 0;
            std::memcpy(&v, p, sizeof(v));
            WriteFloat(w, v, true);
            break;
        }
        case DataTypes_int8_t: {
            int8_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatSigned(v));
            break;
        }
        case DataTypes_uint8_t: {
            uint8_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatUnsigned(v));
            break;
        }
        case DataTypes_int16_t: {
            int16_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatSigned(v));
            break;
        }
        case DataTypes_uint16_t: {
            uint16_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatUnsigned(v));
            break;
        }
        case DataTypes_int32_t: {
            int32_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatSigned(v));
            break;
        }
        case DataTypes_uint32_t: {
            uint32_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_number_text(FormatUnsigned(v));
            break;
        }
        case DataTypes_int64_t: {
            int64_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_string(FormatSigned(v));
            break;
        }
        case DataTypes_uint64_t: {
            uint64_t v = 0;
            std::memcpy(&v, p, sizeof(v));
            w.value_string(FormatUnsigned(v));
            break;
        }
        case DataTypes_cdouble_t: {
            boost::array<double, 2> v = {};
            std::memcpy(v.data(), p, sizeof(v));
            w.begin_object();
            w.key("real");
            WriteFloat(w, v[0], false);
            w.key("imag");
            WriteFloat(w, v[1], false);
            w.end_object();
            break;
        }
        case DataTypes_csingle_t: {
            boost::array<float, 2> v = {};
            std::memcpy(v.data(), p, sizeof(v));
            w.begin_object();
            w.key("real");
            WriteFloat(w, v[0], true);
            w.key("imag");
            WriteFloat(w, v[1], true);
            w.end_object();
            break;
        }
        case DataTypes_bool_t:
            w.value_bool(p[0] != 0);
            break;
        default:
            Fail("invalid numeric type");
        }
    }

    void WriteNumberArray(JsonWriter& w, DataTypes t, const RR_INTRUSIVE_PTR<RRBaseArray>& a)
    {
        size_t es = RRArrayElementSize(t);
        const uint8_t* p = static_cast<const uint8_t*>(a->void_ptr());
        w.begin_array();
        for (size_t i = 0; i < a->size(); i++)
        {
            WriteNumber(w, t, p + i * es);
        }
        w.end_array();
    }

    std::string ArrayToBase64(DataTypes t, const RR_INTRUSIVE_PTR<RRBaseArray>& a)
    {
        size_t es = RRArrayElementSize(t);
        if (a->size() == 0)
            return std::string();
        const unsigned char* p = static_cast<const unsigned char*>(a->void_ptr());
        if (t == DataTypes_bool_t)
        {
            // Writers write 0 for false and 1 for true
            std::vector<unsigned char> b(p, p + a->size());
            for (size_t i = 0; i < b.size(); i++)
                b[i] = b[i] ? 1 : 0;
            return Base64Encode(&b[0], b.size());
        }
        return Base64Encode(p, a->size() * es);
    }

    void WriteB64Envelope(JsonWriter& w, const std::string& b64)
    {
        w.begin_object();
        w.key("$b64value");
        w.value_string(b64);
        w.end_object();
    }

    // Numbers: reading

    double ReadFloat(const JsonValue& v, bool single) const
    {
        if (v.is_number())
        {
            try
            {
                if (single)
                    return ParseSingle(v.text);
                return ParseDouble(v.text);
            }
            catch (JsonError& e)
            {
                Fail(e.what());
            }
        }
        if (v.is_string())
        {
            if (v.text == "NaN")
                return std::numeric_limits<double>::quiet_NaN();
            if (v.text == "Infinity")
                return std::numeric_limits<double>::infinity();
            if (v.text == "-Infinity")
                return -std::numeric_limits<double>::infinity();
        }
        Fail(std::string("expected floating point number, found ") + JsonKindName(v.kind));
        return 0;
    }

    float ReadSingle(const JsonValue& v) const
    {
        if (v.is_number())
        {
            try
            {
                return ParseSingle(v.text);
            }
            catch (JsonError& e)
            {
                Fail(e.what());
            }
        }
        return static_cast<float>(ReadFloat(v, true));
    }

    // Read an integer within [min, max] given as sign and magnitude bounds
    void ReadInteger(const JsonValue& v, bool allow_string, uint64_t max_pos, uint64_t max_neg, bool& neg,
                     uint64_t& mag) const
    {
        const uint64_t max_json_int = 9007199254740991ULL; // 2^53-1
        if (v.is_number())
        {
            // Integers are written without a fraction or exponent, and zero is not written -0
            if (!IsIntegerText(v.text) || !ParseIntegerText(v.text, neg, mag))
                Fail("expected integer without a fraction or exponent, found \"" + v.text + "\"");
            if (neg && mag == 0)
                Fail("integer zero must be written 0, not -0");
            if (allow_string && mag > max_json_int)
                Fail("64-bit integer " + v.text + " written as a JSON number exceeds 2^53-1; write it as a string");
        }
        else if (v.is_string() && allow_string)
        {
            if (!ParseIntegerText(v.text, neg, mag) || (neg && mag == 0))
                Fail("invalid integer string \"" + v.text + "\"");
        }
        else
        {
            Fail(std::string("expected integer, found ") + JsonKindName(v.kind));
        }
        if ((!neg && mag > max_pos) || (neg && mag > max_neg))
            Fail("integer " + v.text + " out of range");
    }

    template <typename T>
    T ReadSigned(const JsonValue& v, bool is64)
    {
        bool neg = false;
        uint64_t mag = 0;
        uint64_t max_pos = static_cast<uint64_t>(std::numeric_limits<T>::max());
        uint64_t max_neg = max_pos + 1;
        ReadInteger(v, is64, max_pos, max_neg, neg, mag);
        if (neg)
        {
            if (mag == max_neg)
                return std::numeric_limits<T>::min();
            return static_cast<T>(-static_cast<T>(mag));
        }
        return static_cast<T>(mag);
    }

    template <typename T>
    T ReadUnsigned(const JsonValue& v, bool is64)
    {
        bool neg = false;
        uint64_t mag = 0;
        uint64_t max_pos = static_cast<uint64_t>(std::numeric_limits<T>::max());
        ReadInteger(v, is64, max_pos, 0, neg, mag);
        return static_cast<T>(mag);
    }

    void ReadNumber(const JsonValue& v, DataTypes t, uint8_t* p)
    {
        switch (t)
        {
        case DataTypes_double_t: {
            double d = ReadFloat(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_single_t: {
            float d = ReadSingle(v);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_int8_t: {
            int8_t d = ReadSigned<int8_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_uint8_t: {
            uint8_t d = ReadUnsigned<uint8_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_int16_t: {
            int16_t d = ReadSigned<int16_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_uint16_t: {
            uint16_t d = ReadUnsigned<uint16_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_int32_t: {
            int32_t d = ReadSigned<int32_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_uint32_t: {
            uint32_t d = ReadUnsigned<uint32_t>(v, false);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_int64_t: {
            int64_t d = ReadSigned<int64_t>(v, true);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_uint64_t: {
            uint64_t d = ReadUnsigned<uint64_t>(v, true);
            std::memcpy(p, &d, sizeof(d));
            break;
        }
        case DataTypes_cdouble_t:
        case DataTypes_csingle_t: {
            if (!v.is_object() || IsEnvelope(v))
                Fail("complex number must be an object with \"real\" and \"imag\"");
            const JsonValue* re = v.find("real");
            const JsonValue* im = v.find("imag");
            if (!re || !im || v.members.size() != 2)
                Fail("complex number must be an object with \"real\" and \"imag\"");
            if (t == DataTypes_cdouble_t)
            {
                boost::array<double, 2> d = {};
                {
                    PathGuard g(path, "real");
                    d[0] = ReadFloat(*re, false);
                }
                {
                    PathGuard g(path, "imag");
                    d[1] = ReadFloat(*im, false);
                }
                std::memcpy(p, d.data(), sizeof(d));
            }
            else
            {
                boost::array<float, 2> d = {};
                {
                    PathGuard g(path, "real");
                    d[0] = ReadSingle(*re);
                }
                {
                    PathGuard g(path, "imag");
                    d[1] = ReadSingle(*im);
                }
                std::memcpy(p, d.data(), sizeof(d));
            }
            break;
        }
        case DataTypes_bool_t: {
            if (!v.is_bool())
                Fail(std::string("expected boolean, found ") + JsonKindName(v.kind));
            p[0] = v.boolean ? 1 : 0;
            break;
        }
        default:
            Fail("invalid numeric type");
        }
    }

    RR_INTRUSIVE_PTR<RRBaseArray> ReadNumberArray(const JsonValue& v, DataTypes t)
    {
        if (!v.is_array())
            Fail(std::string("expected array, found ") + JsonKindName(v.kind));
        RR_INTRUSIVE_PTR<RRBaseArray> a = AllocateRRArrayByType(t, v.items.size());
        size_t es = RRArrayElementSize(t);
        uint8_t* p = static_cast<uint8_t*>(a->void_ptr());
        for (size_t i = 0; i < v.items.size(); i++)
        {
            PathGuard g(path, i);
            ReadNumber(*v.items[i], t, p + i * es);
        }
        return a;
    }

    RR_INTRUSIVE_PTR<RRBaseArray> Base64ToArray(const JsonValue& v, DataTypes t, size_t group) const
    {
        if (!v.is_string())
            Fail("$b64value must be a string");
        std::vector<unsigned char> bytes;
        try
        {
            Base64Decode(v.text, bytes);
        }
        catch (JsonError& e)
        {
            Fail(e.what());
        }
        // group is the element count of a namedarray, from a definition that can be embedded in an untrusted
        // document, so the size is checked rather than left to wrap, to zero for 2^61 elements of 8 bytes
        size_t es = RRArrayElementSize(t);
        if (group == 0 || group > std::numeric_limits<size_t>::max() / es)
            Fail("namedarray element size is too large for $b64value");
        es *= group;
        if (bytes.size() % es != 0)
            Fail("$b64value byte count " + FormatUnsigned(bytes.size()) + " is not a whole number of elements");
        if (t == DataTypes_bool_t)
        {
            // Readers read 0 as false and any other byte as true
            for (size_t i = 0; i < bytes.size(); i++)
                bytes[i] = bytes[i] ? 1 : 0;
        }
        RR_INTRUSIVE_PTR<RRBaseArray> a = AllocateRRArrayByType(t, bytes.size() / RRArrayElementSize(t));
        if (!bytes.empty())
            std::memcpy(a->void_ptr(), &bytes[0], bytes.size());
        return a;
    }

    // Envelopes

    // Validate a possible envelope and return its parts. If declared is not NULL and the envelope
    // has $type, it must name the declared type. If any_length is true and the declared type is a 1-D
    // array, $type may instead state the same element type with any 1-D array length, which is
    // returned in stated_array for the caller to check.
    Unwrapped Unwrap(const JsonValue& v, const TypeDefinition* declared, bool root, bool any_length = true)
    {
        Unwrapped u;
        if (!v.is_object() || !IsEnvelope(v))
        {
            u.plain = &v;
            return u;
        }
        for (size_t i = 0; i < v.members.size(); i++)
        {
            const std::string& k = v.members[i].first;
            if (!IsEnvelopeKey(k))
                Fail("object mixes envelope properties starting with \"$\" with other properties");
            if (!root && (k == ROBDEF_KEY || k == "$schema"))
                Fail("\"" + k + "\" is only allowed at the document root");
        }
        const JsonValue* value = v.find("$value");
        const JsonValue* b64 = v.find("$b64value");
        if ((value && b64) || (!value && !b64))
            Fail("envelope must contain exactly one of \"$value\" and \"$b64value\"");
        if (value && IsEnvelope(*value))
            Fail("envelope \"$value\" must not be another envelope");
        u.plain = value;
        u.b64 = b64;
        u.type = v.find("$type");
        if (u.type)
        {
            if (!u.type->is_string())
                Fail("\"$type\" must be a string");
            if (declared)
            {
                std::string expected = TypeToString(*declared);
                std::string found;
                RR_SHARED_PTR<TypeDefinition> ft;
                {
                    PathGuard g(path, "$type");
                    ft = ParseTypeString(u.type->text);
                    found = TypeToString(*ft);
                }
                if (found != expected)
                {
                    bool other_length = any_length && IsOneDimArray(*declared) && IsOneDimArray(*ft) &&
                                        ElementTypeString(*declared) == ElementTypeString(*ft);
                    if (!other_length)
                        Fail("\"$type\" \"" + u.type->text + "\" does not match declared type \"" + expected + "\"");
                    u.stated_array = ft;
                }
            }
        }
        return u;
    }

    static bool IsOneDimArray(const TypeDefinition& t)
    {
        return t.ArrayType == DataTypes_ArrayTypes_array && t.ContainerType == DataTypes_ContainerTypes_none;
    }

    // The type string of the element type of an array
    std::string ElementTypeString(const TypeDefinition& t)
    {
        RR_SHARED_PTR<TypeDefinition> t2 = ItemType(t);
        t2->ArrayType = DataTypes_ArrayTypes_none;
        t2->ArrayVarLength = false;
        t2->ArrayLength.clear();
        return TypeToString(*t2);
    }

    // The number of elements of a packed 1-D array, or of the flattened array of a multidimarray, of
    // element type t
    size_t ArrayCount(const DataPtr& d, const TypeDefinition& t)
    {
        if (IsNumericType(t.Type))
            return rr_cast<RRBaseArray>(d)->size();
        RR_SHARED_PTR<ServiceEntryDefinition> e = RR_DYNAMIC_POINTER_CAST<ServiceEntryDefinition>(Resolve(t));
        if (!e)
            Fail("invalid array element type");
        NestedPtr n = rr_cast<MessageElementNestedElementList>(d);
        if (e->EntryType == DataTypes_pod_t)
            return n->Elements.size();
        if (e->EntryType != DataTypes_namedarray_t)
            Fail("invalid array element type");
        boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
        return rr_cast<RRBaseArray>(n->Elements.at(0)->GetData())->size() / info.get<1>();
    }

    // Checks the length stated by the $type of an envelope, if it differs from the declared type
    void CheckStatedLength(const Unwrapped& u, const DataPtr& d, const TypeDefinition& t)
    {
        if (u.stated_array)
            CheckArrayLength(*u.stated_array, ArrayCount(d, t));
    }

    // Writing values

    // True if an array of count elements is written as $b64value: always when Base64 is enabled,
    // otherwise when the array is longer than the threshold
    bool UseB64(size_t count) const
    {
        if (impl.use_b64)
            return true;
        return impl.b64_array_length_threshold >= 0 && count > static_cast<size_t>(impl.b64_array_length_threshold);
    }

    // True if this value is written as $b64value at its top level
    bool UseB64ForValue(const ElementPtr& el, const TypeDefinition& t)
    {
        if (!impl.use_b64 && impl.b64_array_length_threshold < 0)
            return false;
        if (t.ContainerType != DataTypes_ContainerTypes_none || t.ArrayType != DataTypes_ArrayTypes_array)
            return false;
        if (IsNumericType(t.Type))
        {
            if (impl.use_b64)
                return true;
            return UseB64(GetArray(el, t.Type)->size());
        }
        if (t.Type == DataTypes_namedtype_t)
        {
            RR_SHARED_PTR<ServiceEntryDefinition> e = RR_DYNAMIC_POINTER_CAST<ServiceEntryDefinition>(Resolve(t));
            if (!e || e->EntryType != DataTypes_namedarray_t)
                return false;
            if (impl.use_b64)
                return true;
            boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
            NestedPtr n = GetNested(el, DataTypes_namedarray_array_t);
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(n, "array", 0), info.get<0>());
            return UseB64(a->size() / info.get<1>());
        }
        return false;
    }

    std::string ValueToBase64(const ElementPtr& el, const TypeDefinition& t)
    {
        if (IsNumericType(t.Type))
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(el, t.Type);
            CheckArrayLength(t, a->size());
            return ArrayToBase64(t.Type, a);
        }
        RR_SHARED_PTR<ServiceEntryDefinition> e = rr_cast<ServiceEntryDefinition>(Resolve(t));
        boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
        NestedPtr n = GetNested(el, DataTypes_namedarray_array_t);
        RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(n, "array", 0), info.get<0>());
        if (a->size() % info.get<1>() != 0)
            Fail("namedarray array length is not a whole number of elements");
        CheckArrayLength(t, a->size() / info.get<1>());
        return ArrayToBase64(info.get<0>(), a);
    }

    void WriteValue(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t, const EnvelopeHeader* hdr)
    {
        bool b64 = UseB64ForValue(el, t);
        if (!hdr && !b64)
        {
            WritePlain(w, el, t);
            return;
        }
        w.begin_object();
        if (hdr)
        {
            if (hdr->schema)
            {
                w.key("$schema");
                w.value_string(*hdr->schema);
            }
            if (hdr->robdefs)
            {
                w.key(ROBDEF_KEY);
                w.begin_array();
                BOOST_FOREACH (const std::string& s, *hdr->robdefs)
                {
                    w.value_string(s);
                }
                w.end_array();
            }
            if (hdr->type)
            {
                w.key("$type");
                w.value_string(*hdr->type);
            }
        }
        if (b64)
        {
            w.key("$b64value");
            w.value_string(ValueToBase64(el, t));
        }
        else
        {
            w.key("$value");
            WritePlain(w, el, t);
        }
        w.end_object();
    }

    static std::string EscapeMapKey(const std::string& k)
    {
        if (!k.empty() && k[0] == '$')
            return "%24" + k.substr(1);
        if (!k.empty() && k[0] == '%')
            return "%25" + k.substr(1);
        return k;
    }

    void WritePlain(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t)
    {
        if (!el)
            Fail("element is null");

        if (t.ContainerType != DataTypes_ContainerTypes_none)
        {
            WriteContainer(w, el, t);
            return;
        }

        if (t.Type == DataTypes_varvalue_t)
        {
            if (ElementDataType(el) == DataTypes_void_t)
            {
                w.value_null();
                return;
            }
            RR_SHARED_PTR<TypeDefinition> vt = InferVarValueType(el);
            std::string vts = TypeToString(*vt);
            EnvelopeHeader h;
            h.type = &vts;
            WriteValue(w, el, *vt, &h);
            return;
        }

        if (t.Type == DataTypes_string_t)
        {
            if (ElementDataType(el) != DataTypes_string_t)
                Fail("expected string data");
            RR_INTRUSIVE_PTR<RRArray<char> > s = el->CastData<RRArray<char> >();
            try
            {
                w.value_string(static_cast<const char*>(s->void_ptr()), s->size());
            }
            catch (JsonError&)
            {
                Fail("string is not valid UTF-8");
            }
            return;
        }

        if (IsNumericType(t.Type))
        {
            WriteNumericValue(w, el, t);
            return;
        }

        if (t.Type != DataTypes_namedtype_t)
            Fail("invalid type");

        RR_SHARED_PTR<NamedTypeDefinition> nt = Resolve(t);
        RR_SHARED_PTR<EnumDefinition> en = RR_DYNAMIC_POINTER_CAST<EnumDefinition>(nt);
        if (en)
        {
            if (t.ArrayType != DataTypes_ArrayTypes_none)
                Fail("enum arrays are not allowed");
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(el, DataTypes_int32_t);
            if (a->size() != 1)
                Fail("enum must be a single int32");
            // An enum is written as its number. Names of enum values are not written
            int32_t v = 0;
            std::memcpy(&v, a->void_ptr(), sizeof(v));
            w.value_number_text(FormatSigned(v));
            return;
        }

        RR_SHARED_PTR<ServiceEntryDefinition> e = rr_cast<ServiceEntryDefinition>(nt);
        switch (e->EntryType)
        {
        case DataTypes_structure_t:
            WriteStructure(w, el, t, e);
            return;
        case DataTypes_pod_t:
            WritePodValue(w, el, t, e);
            return;
        case DataTypes_namedarray_t:
            WriteNamedArrayValue(w, el, t, e);
            return;
        default:
            Fail("invalid named type");
        }
    }

    void WriteContainer(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t)
    {
        if (ElementDataType(el) == DataTypes_void_t)
        {
            w.value_null();
            return;
        }
        RR_SHARED_PTR<TypeDefinition> it = ItemType(t);
        switch (t.ContainerType)
        {
        case DataTypes_ContainerTypes_list: {
            NestedPtr n = GetNested(el, DataTypes_list_t);
            w.begin_array();
            for (size_t i = 0; i < n->Elements.size(); i++)
            {
                PathGuard g(path, i);
                if (ElementNumber(n->Elements[i]) != static_cast<int32_t>(i))
                    Fail("list elements out of order");
                WriteValue(w, n->Elements[i], *it, NULL);
            }
            w.end_array();
            return;
        }
        case DataTypes_ContainerTypes_map_int32: {
            NestedPtr n = GetNested(el, DataTypes_vector_t);
            // A map that did not come from this decoder can hold a key twice, which would be written as a
            // duplicate property name
            std::set<std::string> keys;
            w.begin_object();
            for (size_t i = 0; i < n->Elements.size(); i++)
            {
                std::string k = FormatSigned(ElementNumber(n->Elements[i]));
                PathGuard g(path, k);
                if (!keys.insert(k).second)
                    Fail("map has a duplicate key");
                w.key(k);
                WriteValue(w, n->Elements[i], *it, NULL);
            }
            w.end_object();
            return;
        }
        case DataTypes_ContainerTypes_map_string: {
            NestedPtr n = GetNested(el, DataTypes_dictionary_t);
            std::set<std::string> keys;
            w.begin_object();
            for (size_t i = 0; i < n->Elements.size(); i++)
            {
                std::string k = ElementName(n->Elements[i]);
                PathGuard g(path, k);
                if (!keys.insert(k).second)
                    Fail("map has a duplicate key");
                try
                {
                    w.key(EscapeMapKey(k));
                }
                catch (JsonError&)
                {
                    Fail("map key is not valid UTF-8");
                }
                WriteValue(w, n->Elements[i], *it, NULL);
            }
            w.end_object();
            return;
        }
        default:
            Fail("invalid container type");
        }
    }

    void WriteDims(JsonWriter& w, const RR_INTRUSIVE_PTR<RRArray<uint32_t> >& dims)
    {
        w.begin_array();
        for (size_t i = 0; i < dims->size(); i++)
            w.value_number_text(FormatUnsigned((*dims)[i]));
        w.end_array();
    }

    void WriteDeclaredDims(JsonWriter& w, const std::vector<int32_t>& dims)
    {
        w.begin_array();
        for (size_t i = 0; i < dims.size(); i++)
            w.value_number_text(FormatSigned(dims[i]));
        w.end_array();
    }

    // Reads and checks "dims" of a multidimarray element; returns the element count
    RR_INTRUSIVE_PTR<RRArray<uint32_t> > GetDims(const NestedPtr& n, const TypeDefinition& t, uint64_t& count) const
    {
        RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims =
            rr_cast<RRArray<uint32_t> >(GetArray(FindChild(n, "dims", 0), DataTypes_uint32_t));
        if (dims->size() == 0)
            Fail("multidimarray dims must not be empty");
        count = 1;
        for (size_t i = 0; i < dims->size(); i++)
        {
            if (!MultiplyElementCount(count, (*dims)[i]))
                Fail("multidimarray dims product exceeds 4294967295");
        }
        if (!t.ArrayVarLength)
        {
            if (dims->size() != t.ArrayLength.size())
                Fail("multidimarray dims do not match fixed dimensions");
            for (size_t i = 0; i < dims->size(); i++)
            {
                if ((*dims)[i] != static_cast<uint32_t>(t.ArrayLength[i]))
                    Fail("multidimarray dims do not match fixed dimensions");
            }
        }
        return dims;
    }

    void WriteNumericValue(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t)
    {
        if (t.ArrayType == DataTypes_ArrayTypes_none)
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(el, t.Type);
            if (a->size() != 1)
                Fail("scalar must have exactly one element");
            WriteNumber(w, t.Type, static_cast<const uint8_t*>(a->void_ptr()));
            return;
        }
        if (t.ArrayType == DataTypes_ArrayTypes_array)
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(el, t.Type);
            CheckArrayLength(t, a->size());
            WriteNumberArray(w, t.Type, a);
            return;
        }
        NestedPtr n = GetNested(el, DataTypes_multidimarray_t);
        uint64_t count = 0;
        RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = GetDims(n, t, count);
        RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(n, "array", 1), t.Type);
        if (a->size() != count)
            Fail("multidimarray array length does not match dims");
        w.begin_object();
        w.key("dims");
        WriteDims(w, dims);
        w.key("array");
        if (UseB64(a->size()))
            WriteB64Envelope(w, ArrayToBase64(t.Type, a));
        else
            WriteNumberArray(w, t.Type, a);
        w.end_object();
    }

    void WriteStructure(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t,
                        const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        if (t.ArrayType != DataTypes_ArrayTypes_none)
            Fail("structure arrays are not allowed");
        if (ElementDataType(el) == DataTypes_void_t)
        {
            w.value_null();
            return;
        }
        NestedPtr n = GetNested(el, DataTypes_structure_t);
        CheckTypeName(n, e);
        w.begin_object();
        for (size_t i = 0; i < e->Members.size(); i++)
        {
            RR_SHARED_PTR<PropertyDefinition> p = rr_cast<PropertyDefinition>(e->Members[i]);
            PathGuard g(path, p->Name);
            ElementPtr c = FindChild(n, p->Name, i);
            w.key(p->Name);
            WriteValue(w, c, *p->Type, NULL);
        }
        w.end_object();
    }

    void CheckTypeName(const NestedPtr& n, const RR_SHARED_PTR<ServiceEntryDefinition>& e) const
    {
        std::string tn = n->TypeName.str().to_string();
        if (!tn.empty() && tn != e->ResolveQualifiedName())
            Fail("element type \"" + tn + "\" does not match declared type \"" + e->ResolveQualifiedName() + "\"");
    }

    // Pods

    void WritePodValue(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t,
                       const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        if (t.ArrayType == DataTypes_ArrayTypes_multidimarray)
        {
            NestedPtr n = GetNested(el, DataTypes_pod_multidimarray_t);
            CheckTypeName(n, e);
            uint64_t count = 0;
            RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = GetDims(n, t, count);
            NestedPtr a = GetNested(FindChild(n, "array", 1), DataTypes_pod_array_t);
            if (a->Elements.size() != count)
                Fail("multidimarray array length does not match dims");
            w.begin_object();
            w.key("dims");
            WriteDims(w, dims);
            w.key("array");
            {
                PathGuard g(path, "array");
                WritePodArray(w, a, e);
            }
            w.end_object();
            return;
        }
        NestedPtr n = GetNested(el, DataTypes_pod_array_t);
        CheckTypeName(n, e);
        if (t.ArrayType == DataTypes_ArrayTypes_none)
        {
            if (n->Elements.size() != 1 || ElementNumber(n->Elements[0]) != 0)
                Fail("invalid pod scalar");
            WritePod(w, GetNested(n->Elements[0], DataTypes_pod_t), e);
            return;
        }
        CheckArrayLength(t, n->Elements.size());
        WritePodArray(w, n, e);
    }

    void WritePodArray(JsonWriter& w, const NestedPtr& n, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        w.begin_array();
        for (size_t i = 0; i < n->Elements.size(); i++)
        {
            PathGuard g(path, i);
            if (ElementNumber(n->Elements[i]) != static_cast<int32_t>(i))
                Fail("pod array elements out of order");
            WritePod(w, GetNested(n->Elements[i], DataTypes_pod_t), e);
        }
        w.end_array();
    }

    void WritePod(JsonWriter& w, const NestedPtr& n, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        w.begin_object();
        for (size_t i = 0; i < e->Members.size(); i++)
        {
            RR_SHARED_PTR<PropertyDefinition> p = rr_cast<PropertyDefinition>(e->Members[i]);
            PathGuard g(path, p->Name);
            const TypeDefinition& ft = *p->Type;
            ElementPtr c = FindChild(n, p->Name, i);
            w.key(p->Name);
            if (IsNumericType(ft.Type))
            {
                RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(c, ft.Type);
                if (ft.ArrayType == DataTypes_ArrayTypes_none)
                {
                    if (a->size() != 1)
                        Fail("scalar must have exactly one element");
                    WriteNumber(w, ft.Type, static_cast<const uint8_t*>(a->void_ptr()));
                }
                else if (ft.ArrayType == DataTypes_ArrayTypes_array)
                {
                    CheckArrayLength(ft, a->size());
                    if (UseB64(a->size()))
                        WriteB64Envelope(w, ArrayToBase64(ft.Type, a));
                    else
                        WriteNumberArray(w, ft.Type, a);
                }
                else
                {
                    if (a->size() != DeclaredCount(ft.ArrayLength))
                        Fail("pod multidimarray field length does not match dimensions");
                    w.begin_object();
                    w.key("dims");
                    WriteDeclaredDims(w, ft.ArrayLength);
                    w.key("array");
                    if (UseB64(a->size()))
                        WriteB64Envelope(w, ArrayToBase64(ft.Type, a));
                    else
                        WriteNumberArray(w, ft.Type, a);
                    w.end_object();
                }
                continue;
            }
            if (ft.Type != DataTypes_namedtype_t)
                Fail("invalid pod field type");
            RR_SHARED_PTR<ServiceEntryDefinition> fe = RR_DYNAMIC_POINTER_CAST<ServiceEntryDefinition>(Resolve(ft));
            if (!fe)
                Fail("invalid pod field type");
            if (fe->EntryType == DataTypes_pod_t)
            {
                NestedPtr fa = GetNested(c, DataTypes_pod_array_t);
                if (ft.ArrayType == DataTypes_ArrayTypes_none)
                {
                    if (fa->Elements.size() != 1)
                        Fail("invalid pod scalar");
                    WritePod(w, GetNested(fa->Elements[0], DataTypes_pod_t), fe);
                }
                else if (ft.ArrayType == DataTypes_ArrayTypes_array)
                {
                    CheckArrayLength(ft, fa->Elements.size());
                    WritePodArray(w, fa, fe);
                }
                else
                {
                    if (fa->Elements.size() != DeclaredCount(ft.ArrayLength))
                        Fail("pod multidimarray field length does not match dimensions");
                    w.begin_object();
                    w.key("dims");
                    WriteDeclaredDims(w, ft.ArrayLength);
                    w.key("array");
                    WritePodArray(w, fa, fe);
                    w.end_object();
                }
            }
            else if (fe->EntryType == DataTypes_namedarray_t)
            {
                boost::tuple<DataTypes, size_t> info = NamedArrayInfo(fe);
                NestedPtr fa = GetNested(c, DataTypes_namedarray_array_t);
                RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(fa, "array", 0), info.get<0>());
                if (a->size() % info.get<1>() != 0)
                    Fail("namedarray array length is not a whole number of elements");
                size_t count = a->size() / info.get<1>();
                if (ft.ArrayType == DataTypes_ArrayTypes_none)
                {
                    if (count != 1)
                        Fail("invalid namedarray scalar");
                    WriteNamedArrayElements(w, a, info, fe, false);
                }
                else if (ft.ArrayType == DataTypes_ArrayTypes_array)
                {
                    CheckArrayLength(ft, count);
                    if (UseB64(count))
                        WriteB64Envelope(w, ArrayToBase64(info.get<0>(), a));
                    else
                        WriteNamedArrayElements(w, a, info, fe, true);
                }
                else
                {
                    if (count != DeclaredCount(ft.ArrayLength))
                        Fail("pod multidimarray field length does not match dimensions");
                    w.begin_object();
                    w.key("dims");
                    WriteDeclaredDims(w, ft.ArrayLength);
                    w.key("array");
                    if (UseB64(count))
                        WriteB64Envelope(w, ArrayToBase64(info.get<0>(), a));
                    else
                        WriteNamedArrayElements(w, a, info, fe, true);
                    w.end_object();
                }
            }
            else
            {
                Fail("invalid pod field type");
            }
        }
        w.end_object();
    }

    // Named arrays

    void WriteNamedArrayValue(JsonWriter& w, const ElementPtr& el, const TypeDefinition& t,
                              const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
        if (t.ArrayType == DataTypes_ArrayTypes_multidimarray)
        {
            NestedPtr n = GetNested(el, DataTypes_namedarray_multidimarray_t);
            CheckTypeName(n, e);
            uint64_t count = 0;
            RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = GetDims(n, t, count);
            NestedPtr an = GetNested(FindChild(n, "array", 1), DataTypes_namedarray_array_t);
            RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(an, "array", 0), info.get<0>());
            uint64_t total = count;
            if (!MultiplyElementCount(total, info.get<1>()) || a->size() != total)
                Fail("multidimarray array length does not match dims");
            w.begin_object();
            w.key("dims");
            WriteDims(w, dims);
            w.key("array");
            {
                PathGuard g(path, "array");
                if (UseB64(static_cast<size_t>(count)))
                    WriteB64Envelope(w, ArrayToBase64(info.get<0>(), a));
                else
                    WriteNamedArrayElements(w, a, info, e, true);
            }
            w.end_object();
            return;
        }
        NestedPtr n = GetNested(el, DataTypes_namedarray_array_t);
        CheckTypeName(n, e);
        RR_INTRUSIVE_PTR<RRBaseArray> a = GetArray(FindChild(n, "array", 0), info.get<0>());
        if (a->size() % info.get<1>() != 0)
            Fail("namedarray array length is not a whole number of elements");
        size_t count = a->size() / info.get<1>();
        if (t.ArrayType == DataTypes_ArrayTypes_none)
        {
            if (count != 1)
                Fail("invalid namedarray scalar");
            WriteNamedArrayElements(w, a, info, e, false);
            return;
        }
        CheckArrayLength(t, count);
        WriteNamedArrayElements(w, a, info, e, true);
    }

    void WriteNamedArrayElements(JsonWriter& w, const RR_INTRUSIVE_PTR<RRBaseArray>& a,
                                 const boost::tuple<DataTypes, size_t>& info,
                                 const RR_SHARED_PTR<ServiceEntryDefinition>& e, bool as_array)
    {
        const uint8_t* p = static_cast<const uint8_t*>(a->void_ptr());
        size_t es = RRArrayElementSize(info.get<0>());
        const uint8_t* end = p + a->size() * es;
        if (!as_array)
        {
            WriteNamedArrayFields(w, e, info.get<0>(), p, es, end);
            return;
        }
        size_t count = a->size() / info.get<1>();
        w.begin_array();
        for (size_t i = 0; i < count; i++)
        {
            PathGuard g(path, i);
            WriteNamedArrayFields(w, e, info.get<0>(), p, es, end);
        }
        w.end_array();
    }

    // The fields are found with Resolve(), but the element count of the array comes from NamedArrayInfo(), which can
    // resolve the type of a field to another definition. end is the end of the array, so that a namedarray with
    // more elements than were counted is an error instead of a read past the array
    void WriteNamedArrayFields(JsonWriter& w, const RR_SHARED_PTR<ServiceEntryDefinition>& e, DataTypes et,
                               const uint8_t*& p, size_t es, const uint8_t* end)
    {
        w.begin_object();
        BOOST_FOREACH (const RR_SHARED_PTR<MemberDefinition>& m, e->Members)
        {
            RR_SHARED_PTR<PropertyDefinition> pd = rr_cast<PropertyDefinition>(m);
            const TypeDefinition& ft = *pd->Type;
            w.key(pd->Name);
            size_t count = ft.ArrayType == DataTypes_ArrayTypes_none ? 1 : DeclaredCount(ft.ArrayLength);
            RR_SHARED_PTR<ServiceEntryDefinition> fe;
            if (ft.Type == DataTypes_namedtype_t)
                fe = rr_cast<ServiceEntryDefinition>(Resolve(ft));
            if (ft.ArrayType == DataTypes_ArrayTypes_multidimarray)
            {
                w.begin_object();
                w.key("dims");
                WriteDeclaredDims(w, ft.ArrayLength);
                w.key("array");
            }
            if (ft.ArrayType != DataTypes_ArrayTypes_none)
                w.begin_array();
            for (size_t i = 0; i < count; i++)
            {
                if (fe)
                {
                    WriteNamedArrayFields(w, fe, et, p, es, end);
                }
                else
                {
                    CheckNamedArraySpace(p, es, end);
                    WriteNumber(w, et, p);
                    p += es;
                }
            }
            if (ft.ArrayType != DataTypes_ArrayTypes_none)
                w.end_array();
            if (ft.ArrayType == DataTypes_ArrayTypes_multidimarray)
                w.end_object();
        }
        w.end_object();
    }

    // Reading values

    DataPtr ReadValue(const JsonValue& v, const TypeDefinition& t)
    {
        if (t.Type == DataTypes_varvalue_t && t.ContainerType == DataTypes_ContainerTypes_none)
        {
            if (v.is_null())
                return DataPtr();
            if (!IsEnvelope(v))
                Fail("varvalue must be null or an envelope with \"$type\"");
            Unwrapped u = Unwrap(v, NULL, false);
            if (!u.type)
                Fail("varvalue envelope must have \"$type\"");
            RR_SHARED_PTR<TypeDefinition> vt;
            {
                PathGuard g(path, "$type");
                vt = ParseTypeString(u.type->text);
            }
            if (u.b64)
            {
                PathGuard g(path, "$b64value");
                return ReadBase64Value(*u.b64, *vt);
            }
            PathGuard g(path, "$value");
            return ReadPlain(*u.plain, *vt);
        }

        Unwrapped u = Unwrap(v, &t, false);
        DataPtr d;
        if (u.b64)
        {
            PathGuard g(path, "$b64value");
            d = ReadBase64Value(*u.b64, t);
        }
        else if (u.plain != &v)
        {
            PathGuard g(path, "$value");
            d = ReadPlain(*u.plain, t);
        }
        else
        {
            return ReadPlain(v, t);
        }
        CheckStatedLength(u, d, t);
        return d;
    }

    // Reads the "array" of a multidimensional array of type t: a JSON array of the plain form of the
    // elements, or an envelope holding one, whose $type, if present, is exactly the element type as a
    // variable length array. Returns the packed flat array, with its length checked against count.
    DataPtr ReadMultiDimArrayPart(const JsonValue& v, const TypeDefinition& t, uint64_t count)
    {
        RR_SHARED_PTR<TypeDefinition> flat = FlatArrayType(t, true);
        Unwrapped u = Unwrap(v, flat.get(), false, false);
        DataPtr d;
        if (u.b64)
        {
            PathGuard g(path, "$b64value");
            d = ReadBase64Value(*u.b64, *flat);
        }
        else if (u.plain != &v)
        {
            PathGuard g(path, "$value");
            d = ReadPlain(*u.plain, *flat);
        }
        else
        {
            d = ReadPlain(v, *flat);
        }
        if (ArrayCount(d, *flat) != count)
            Fail("multidimarray array length does not match the product of dims");
        return d;
    }

    DataPtr ReadBase64Value(const JsonValue& v, const TypeDefinition& t)
    {
        if (t.ContainerType == DataTypes_ContainerTypes_none && t.ArrayType != DataTypes_ArrayTypes_multidimarray)
        {
            if (IsNumericType(t.Type))
            {
                RR_INTRUSIVE_PTR<RRBaseArray> a = Base64ToArray(v, t.Type, 1);
                if (t.ArrayType == DataTypes_ArrayTypes_none && a->size() != 1)
                    Fail("$b64value of a scalar must hold exactly one element");
                CheckArrayLength(t, a->size());
                return a;
            }
            if (t.Type == DataTypes_namedtype_t)
            {
                RR_SHARED_PTR<ServiceEntryDefinition> e = RR_DYNAMIC_POINTER_CAST<ServiceEntryDefinition>(Resolve(t));
                if (e && e->EntryType == DataTypes_namedarray_t)
                {
                    boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
                    RR_INTRUSIVE_PTR<RRBaseArray> a = Base64ToArray(v, info.get<0>(), info.get<1>());
                    size_t count = a->size() / info.get<1>();
                    if (t.ArrayType == DataTypes_ArrayTypes_none && count != 1)
                        Fail("$b64value of a namedarray scalar must hold exactly one element");
                    CheckArrayLength(t, count);
                    return MakeNamedArrayList(a, e);
                }
            }
        }
        Fail("$b64value is not allowed for type \"" + TypeToString(t) + "\"");
        return DataPtr();
    }

    NestedPtr MakeNamedArrayList(const RR_INTRUSIVE_PTR<RRBaseArray>& a, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        ElementVec v;
        v.push_back(MakeNamed("array", a));
        return CreateMessageElementNestedElementList(DataTypes_namedarray_array_t, e->ResolveQualifiedName(), v);
    }

    void RequireNotNull(const JsonValue& v, const TypeDefinition& t) const
    {
        if (v.is_null())
            Fail("value of type \"" + TypeToString(t) + "\" must not be null");
    }

    DataPtr ReadPlain(const JsonValue& v, const TypeDefinition& t)
    {
        if (t.ContainerType != DataTypes_ContainerTypes_none)
            return ReadContainer(v, t);

        if (t.Type == DataTypes_varvalue_t)
            return ReadValue(v, t);

        if (t.Type == DataTypes_string_t)
        {
            if (!v.is_string())
                Fail(std::string("expected string, found ") + JsonKindName(v.kind));
            return stringToRRArray(v.text);
        }

        if (IsNumericType(t.Type))
            return ReadNumericValue(v, t);

        if (t.Type != DataTypes_namedtype_t)
            Fail("invalid type");

        RR_SHARED_PTR<NamedTypeDefinition> nt = Resolve(t);
        RR_SHARED_PTR<EnumDefinition> en = RR_DYNAMIC_POINTER_CAST<EnumDefinition>(nt);
        if (en)
            return ReadEnum(v, t);

        RR_SHARED_PTR<ServiceEntryDefinition> e = rr_cast<ServiceEntryDefinition>(nt);
        switch (e->EntryType)
        {
        case DataTypes_structure_t:
            return ReadStructure(v, t, e);
        case DataTypes_pod_t:
            return ReadPodValue(v, t, e);
        case DataTypes_namedarray_t:
            return ReadNamedArrayValue(v, t, e);
        default:
            Fail("invalid named type");
            return DataPtr();
        }
    }

    DataPtr ReadContainer(const JsonValue& v, const TypeDefinition& t)
    {
        if (v.is_null())
            return DataPtr();
        RR_SHARED_PTR<TypeDefinition> it = ItemType(t);
        ElementVec out;
        switch (t.ContainerType)
        {
        case DataTypes_ContainerTypes_list: {
            if (!v.is_array())
                Fail(std::string("list must be an array or null, found ") + JsonKindName(v.kind));
            out.reserve(v.items.size());
            for (size_t i = 0; i < v.items.size(); i++)
            {
                PathGuard g(path, i);
                out.push_back(MakeNumbered(static_cast<int32_t>(i), ReadValue(*v.items[i], *it)));
            }
            return CreateMessageElementNestedElementList(DataTypes_list_t, "", out);
        }
        case DataTypes_ContainerTypes_map_int32: {
            if (!v.is_object())
                Fail(std::string("map must be an object or null, found ") + JsonKindName(v.kind));
            out.reserve(v.members.size());
            for (size_t i = 0; i < v.members.size(); i++)
            {
                const std::string& k = v.members[i].first;
                PathGuard g(path, k);
                bool neg = false;
                uint64_t mag = 0;
                if (!ParseIntegerText(k, neg, mag) || (neg && mag == 0) ||
                    (!neg && mag > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) ||
                    (neg && mag > static_cast<uint64_t>(std::numeric_limits<int32_t>::max()) + 1))
                    Fail("invalid int32 map key \"" + k + "\"");
                int32_t key = neg ? static_cast<int32_t>(-static_cast<int64_t>(mag)) : static_cast<int32_t>(mag);
                out.push_back(MakeNumbered(key, ReadValue(*v.members[i].second, *it)));
            }
            return CreateMessageElementNestedElementList(DataTypes_vector_t, "", out);
        }
        case DataTypes_ContainerTypes_map_string: {
            if (!v.is_object())
                Fail(std::string("map must be an object or null, found ") + JsonKindName(v.kind));
            if (IsEnvelope(v))
                Fail("object mixes envelope properties starting with \"$\" with other properties");
            out.reserve(v.members.size());
            for (size_t i = 0; i < v.members.size(); i++)
            {
                std::string k = v.members[i].first;
                PathGuard g(path, k);
                if (!k.empty() && k[0] == '%')
                {
                    if (boost::starts_with(k, "%24"))
                        k = "$" + k.substr(3);
                    else if (boost::starts_with(k, "%25"))
                        k = "%" + k.substr(3);
                    else
                        Fail("invalid map key escape \"" + k + "\"");
                }
                out.push_back(MakeNamed(k, ReadValue(*v.members[i].second, *it)));
            }
            return CreateMessageElementNestedElementList(DataTypes_dictionary_t, "", out);
        }
        default:
            Fail("invalid container type");
            return DataPtr();
        }
    }

    // Reads {dims, array} for a multidimarray value. Returns dims, and the array JSON value
    RR_INTRUSIVE_PTR<RRArray<uint32_t> > ReadDims(const JsonValue& v, const TypeDefinition& t,
                                                  const JsonValue*& array_v, uint64_t& count)
    {
        if (!v.is_object() || IsEnvelope(v))
            Fail(std::string("multidimarray must be an object with \"dims\" and \"array\", found ") +
                 JsonKindName(v.kind));
        const JsonValue* dv = v.find("dims");
        array_v = v.find("array");
        if (!dv || !array_v || v.members.size() != 2)
            Fail("multidimarray must be an object with exactly \"dims\" and \"array\"");
        RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims;
        {
            PathGuard g(path, "dims");
            dims = rr_cast<RRArray<uint32_t> >(ReadNumberArray(*dv, DataTypes_uint32_t));
        }
        if (dims->size() == 0)
            Fail("multidimarray dims must not be empty");
        count = 1;
        for (size_t i = 0; i < dims->size(); i++)
        {
            if (!MultiplyElementCount(count, (*dims)[i]))
                Fail("multidimarray dims product exceeds 4294967295");
        }
        if (!t.ArrayVarLength)
        {
            bool ok = dims->size() == t.ArrayLength.size();
            for (size_t i = 0; ok && i < dims->size(); i++)
                ok = (*dims)[i] == static_cast<uint32_t>(t.ArrayLength[i]);
            if (!ok)
                Fail("multidimarray dims do not match the declared dimensions");
        }
        return dims;
    }

    DataPtr MakeMultiDim(DataTypes type, const std::string& type_name, const RR_INTRUSIVE_PTR<RRArray<uint32_t> >& dims,
                         const DataPtr& array)
    {
        ElementVec v;
        v.push_back(MakeNamed("dims", dims));
        v.push_back(MakeNamed("array", array));
        return CreateMessageElementNestedElementList(type, type_name, v);
    }

    DataPtr ReadNumericValue(const JsonValue& v, const TypeDefinition& t)
    {
        RequireNotNull(v, t);
        if (t.ArrayType == DataTypes_ArrayTypes_none)
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = AllocateRRArrayByType(t.Type, 1);
            ReadNumber(v, t.Type, static_cast<uint8_t*>(a->void_ptr()));
            return a;
        }
        if (t.ArrayType == DataTypes_ArrayTypes_array)
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = ReadNumberArray(v, t.Type);
            CheckArrayLength(t, a->size());
            return a;
        }
        const JsonValue* av = NULL;
        uint64_t count = 0;
        RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = ReadDims(v, t, av, count);
        PathGuard g(path, "array");
        DataPtr a = ReadMultiDimArrayPart(*av, t, count);
        return MakeMultiDim(DataTypes_multidimarray_t, "", dims, a);
    }

    // An enum is read only as its number, an int32. Names and other forms are rejected. A number that
    // has no name in the definition is not an error.
    DataPtr ReadEnum(const JsonValue& v, const TypeDefinition& t)
    {
        if (t.ArrayType != DataTypes_ArrayTypes_none)
            Fail("enum arrays are not allowed");
        RequireNotNull(v, t);
        if (!v.is_number())
            Fail(std::string("enum must be written as its number, found ") + JsonKindName(v.kind));
        return ScalarToRRArray<int32_t>(ReadSigned<int32_t>(v, false));
    }

    void CheckFieldNames(const JsonValue& v) const
    {
        for (size_t i = 0; i < v.members.size(); i++)
        {
            if (!IsValidFieldName(v.members[i].first))
                Fail("\"" + v.members[i].first + "\" is not a valid field name");
        }
    }

    const JsonValue& RequireField(const JsonValue& v, const std::string& name,
                                  const RR_SHARED_PTR<ServiceEntryDefinition>& e) const
    {
        const JsonValue* f = v.find(name);
        if (!f)
            Fail("missing field \"" + name + "\" of " + e->ResolveQualifiedName());
        return *f;
    }

    DataPtr ReadStructure(const JsonValue& v, const TypeDefinition& t, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        if (t.ArrayType != DataTypes_ArrayTypes_none)
            Fail("structure arrays are not allowed");
        if (v.is_null())
            return DataPtr();
        if (!v.is_object())
            Fail(std::string("structure must be an object or null, found ") + JsonKindName(v.kind));
        CheckFieldNames(v);
        ElementVec out;
        out.reserve(e->Members.size());
        BOOST_FOREACH (const RR_SHARED_PTR<MemberDefinition>& m, e->Members)
        {
            RR_SHARED_PTR<PropertyDefinition> p = rr_cast<PropertyDefinition>(m);
            const JsonValue& f = RequireField(v, p->Name, e);
            PathGuard g(path, p->Name);
            out.push_back(MakeNamed(p->Name, ReadValue(f, *p->Type)));
        }
        return CreateMessageElementNestedElementList(DataTypes_structure_t, e->ResolveQualifiedName(), out);
    }

    // Pods

    NestedPtr MakePodArray(const ElementVec& pods, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        return CreateMessageElementNestedElementList(DataTypes_pod_array_t, e->ResolveQualifiedName(), pods);
    }

    // Reads a JSON array of pod objects into numbered pod elements
    void ReadPodArray(const JsonValue& v, const RR_SHARED_PTR<ServiceEntryDefinition>& e, ElementVec& out)
    {
        if (!v.is_array())
            Fail(std::string("pod array must be an array, found ") + JsonKindName(v.kind));
        out.reserve(v.items.size());
        for (size_t i = 0; i < v.items.size(); i++)
        {
            PathGuard g(path, i);
            out.push_back(MakeNumbered(static_cast<int32_t>(i), ReadPod(*v.items[i], e)));
        }
    }

    DataPtr ReadPodValue(const JsonValue& v, const TypeDefinition& t, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        RequireNotNull(v, t);
        ElementVec pods;
        if (t.ArrayType == DataTypes_ArrayTypes_none)
        {
            pods.push_back(MakeNumbered(0, ReadPod(v, e)));
            return MakePodArray(pods, e);
        }
        if (t.ArrayType == DataTypes_ArrayTypes_array)
        {
            ReadPodArray(v, e, pods);
            CheckArrayLength(t, pods.size());
            return MakePodArray(pods, e);
        }
        const JsonValue* av = NULL;
        uint64_t count = 0;
        RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = ReadDims(v, t, av, count);
        DataPtr a;
        {
            PathGuard g(path, "array");
            a = ReadMultiDimArrayPart(*av, t, count);
        }
        return MakeMultiDim(DataTypes_pod_multidimarray_t, e->ResolveQualifiedName(), dims, a);
    }

    // Reads a field of a pod whose declared type is a fixed size multidimarray: {dims, array}, or the
    // flattened array alone. v is the plain value of the field. Returns the packed flat array.
    DataPtr ReadFixedMultiDimField(const JsonValue& v, const TypeDefinition& ft)
    {
        uint64_t count = DeclaredCount(ft.ArrayLength);
        if (v.is_object() && !IsEnvelope(v))
        {
            const JsonValue* av = NULL;
            uint64_t dims_count = 0;
            ReadDims(v, ft, av, dims_count);
            PathGuard g(path, "array");
            return ReadMultiDimArrayPart(*av, ft, count);
        }
        return ReadMultiDimArrayPart(v, ft, count);
    }

    NestedPtr ReadPod(const JsonValue& v, const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        if (IsEnvelope(v))
            Fail("an element of an array must not be an envelope");
        if (!v.is_object())
            Fail(std::string("pod must be an object, found ") + JsonKindName(v.kind));
        CheckFieldNames(v);
        ElementVec out;
        out.reserve(e->Members.size());
        BOOST_FOREACH (const RR_SHARED_PTR<MemberDefinition>& m, e->Members)
        {
            RR_SHARED_PTR<PropertyDefinition> p = rr_cast<PropertyDefinition>(m);
            const TypeDefinition& ft = *p->Type;
            const JsonValue& f0 = RequireField(v, p->Name, e);
            PathGuard g(path, p->Name);
            Unwrapped u = Unwrap(f0, &ft, false);
            const JsonValue* f = u.plain;
            PathGuard g2(path, u.b64 ? "$b64value" : (f != &f0 ? "$value" : ""));

            RR_SHARED_PTR<ServiceEntryDefinition> fe;
            if (!IsNumericType(ft.Type))
            {
                if (ft.Type == DataTypes_namedtype_t)
                    fe = RR_DYNAMIC_POINTER_CAST<ServiceEntryDefinition>(Resolve(ft));
                if (!fe || (fe->EntryType != DataTypes_pod_t && fe->EntryType != DataTypes_namedarray_t))
                    Fail("invalid pod field type");
            }

            DataPtr d;
            if (ft.ArrayType == DataTypes_ArrayTypes_multidimarray)
            {
                // Base64 is allowed for the flattened array of a fixed size multidimensional field
                if (u.b64)
                    d = ReadBase64Value(*u.b64, *FlatArrayType(ft, false));
                else
                    d = ReadFixedMultiDimField(*f, ft);
            }
            else if (u.b64)
            {
                d = ReadBase64Value(*u.b64, ft);
            }
            else
            {
                d = ReadPlain(*f, ft);
            }
            CheckStatedLength(u, d, ft);
            out.push_back(MakeNamed(p->Name, d));
        }
        return CreateMessageElementNestedElementList(DataTypes_pod_t, "", out);
    }

    // Named arrays

    DataPtr ReadNamedArrayValue(const JsonValue& v, const TypeDefinition& t,
                                const RR_SHARED_PTR<ServiceEntryDefinition>& e)
    {
        RequireNotNull(v, t);
        boost::tuple<DataTypes, size_t> info = NamedArrayInfo(e);
        if (t.ArrayType == DataTypes_ArrayTypes_multidimarray)
        {
            const JsonValue* av = NULL;
            uint64_t count = 0;
            RR_INTRUSIVE_PTR<RRArray<uint32_t> > dims = ReadDims(v, t, av, count);
            PathGuard g(path, "array");
            DataPtr a = ReadMultiDimArrayPart(*av, t, count);
            return MakeMultiDim(DataTypes_namedarray_multidimarray_t, e->ResolveQualifiedName(), dims, a);
        }
        size_t n = 1;
        const std::vector<const JsonValue*>* items = NULL;
        if (t.ArrayType == DataTypes_ArrayTypes_array)
        {
            if (!v.is_array())
                Fail(std::string("namedarray array must be an array, found ") + JsonKindName(v.kind));
            items = &v.items;
            n = v.items.size();
            CheckArrayLength(t, n);
        }
        // The element count of the namedarray comes from its definition, which can be embedded in an untrusted
        // document, so the product is checked rather than left to wrap
        uint64_t total = n;
        if (!MultiplyElementCount(total, info.get<1>()))
            Fail("namedarray array element count exceeds 4294967295");
        // Check against the text before allocating: a definition can declare billions of elements that a short
        // document never supplies
        if (total > input_size)
            Fail("namedarray array element count exceeds the length of the JSON text");
        RR_INTRUSIVE_PTR<RRBaseArray> a = AllocateRRArrayByType(info.get<0>(), static_cast<size_t>(total));
        uint8_t* p = static_cast<uint8_t*>(a->void_ptr());
        size_t es = RRArrayElementSize(info.get<0>());
        // Each namedarray must fill exactly its part of the array: see ReadNamedArrayFields()
        const size_t element_size = info.get<1>() * es;
        for (size_t i = 0; i < n; i++)
        {
            PathGuard g(path, items ? FormatUnsigned(i) : std::string());
            const uint8_t* element_end = p + element_size;
            ReadNamedArrayFields(items ? *(*items)[i] : v, e, info.get<0>(), p, es, element_end);
            if (p != element_end)
                Fail("namedarray fields do not match the element count of its definition");
        }
        return MakeNamedArrayList(a, e);
    }

    // Reads the fields of a namedarray in plain form. v is never an envelope: it is a scalar already
    // taken out of its envelope, or an element of an array, which must be plain.
    // The fields are found with Resolve(), but the array was allocated from NamedArrayInfo(), which can resolve
    // the type of a field to another definition: one that a known definition imports and was verified with,
    // where Resolve() finds the definition of that name embedded in the document. end is the end of the elements
    // of this namedarray, so that a namedarray with more elements than were allocated is an error instead of a
    // write past the array.
    void ReadNamedArrayFields(const JsonValue& v, const RR_SHARED_PTR<ServiceEntryDefinition>& e, DataTypes et,
                              uint8_t*& p, size_t es, const uint8_t* end)
    {
        if (IsEnvelope(v))
            Fail("an element of an array must not be an envelope");
        if (!v.is_object())
            Fail(std::string("namedarray must be an object, found ") + JsonKindName(v.kind));
        CheckFieldNames(v);
        BOOST_FOREACH (const RR_SHARED_PTR<MemberDefinition>& m, e->Members)
        {
            RR_SHARED_PTR<PropertyDefinition> pd = rr_cast<PropertyDefinition>(m);
            const TypeDefinition& ft = *pd->Type;
            const JsonValue& f0 = RequireField(v, pd->Name, e);
            PathGuard g(path, pd->Name);
            Unwrapped u = Unwrap(f0, &ft, false);
            if (u.b64)
                Fail("$b64value is not allowed for the fields of a namedarray");
            const JsonValue* f = u.plain;
            PathGuard g1(path, f != &f0 ? "$value" : "");
            RR_SHARED_PTR<ServiceEntryDefinition> fe;
            if (ft.Type == DataTypes_namedtype_t)
                fe = rr_cast<ServiceEntryDefinition>(Resolve(ft));
            if (ft.ArrayType == DataTypes_ArrayTypes_none)
            {
                if (fe)
                {
                    ReadNamedArrayFields(*f, fe, et, p, es, end);
                }
                else
                {
                    CheckNamedArraySpace(p, es, end);
                    ReadNumber(*f, et, p);
                    p += es;
                }
                continue;
            }
            if (ft.ArrayType != DataTypes_ArrayTypes_array || ft.ArrayVarLength)
                Fail("invalid namedarray field type");
            size_t count = DeclaredCount(ft.ArrayLength);
            if (!f->is_array())
                Fail(std::string("expected array, found ") + JsonKindName(f->kind));
            if (f->items.size() != count)
                Fail("namedarray field array length does not match its fixed length");
            if (u.stated_array)
                CheckArrayLength(*u.stated_array, count);
            for (size_t i = 0; i < count; i++)
            {
                PathGuard g2(path, i);
                if (fe)
                {
                    ReadNamedArrayFields(*f->items[i], fe, et, p, es, end);
                }
                else
                {
                    if (IsEnvelope(*f->items[i]))
                        Fail("an element of an array must not be an envelope");
                    CheckNamedArraySpace(p, es, end);
                    ReadNumber(*f->items[i], et, p);
                    p += es;
                }
            }
        }
    }

    void CheckNamedArraySpace(const uint8_t* p, size_t es, const uint8_t* end) const
    {
        if (static_cast<size_t>(end - p) < es)
            Fail("namedarray fields do not match the element count of its definition");
    }

    // Documents

    void CheckSchema(const JsonValue& root) const
    {
        const JsonValue* s = root.find("$schema");
        if (!s)
            return;
        if (!s->is_string())
            Fail("\"$schema\" must be a string");
        if (!boost::starts_with(s->text, JSON_SCHEMA_PREFIX))
            return;
        // The URI of this standard: the text after the prefix must be "<major>.<minor>/", each one or
        // more decimal digits. Any minor version of major version 1 is accepted. Any other string is the
        // URI of another schema, and the document is version 1.
        const std::string& t = s->text;
        size_t i = std::strlen(JSON_SCHEMA_PREFIX);
        size_t major_start = i;
        while (i < t.size() && t[i] >= '0' && t[i] <= '9')
            i++;
        size_t major_end = i;
        bool ok = major_end > major_start && i < t.size() && t[i] == '.';
        if (ok)
        {
            i++;
            size_t minor_start = i;
            while (i < t.size() && t[i] >= '0' && t[i] <= '9')
                i++;
            ok = i > minor_start && i < t.size() && t[i] == '/';
        }
        if (!ok)
            Fail("invalid Robot Raconteur JSON schema URI \"" + t + "\"");
        // Only major version 1 is supported, written "1" as the schema requires
        if (t.substr(major_start, major_end - major_start) != "1")
            Fail("unsupported Robot Raconteur JSON schema major version in \"" + t + "\"");
    }

    void LoadEmbeddedDefs(const JsonValue& root)
    {
        const JsonValue* r = root.find(ROBDEF_KEY);
        if (!r || !impl.use_doc_defs)
            return;
        PathGuard g(path, ROBDEF_KEY);
        if (!r->is_array())
            Fail("\"$robotraconteur-robdef\" must be an array of strings");
        std::set<std::string> names;
        for (size_t i = 0; i < r->items.size(); i++)
        {
            PathGuard g2(path, i);
            if (!r->items[i]->is_string())
                Fail("\"$robotraconteur-robdef\" must be an array of strings");
            RR_SHARED_PTR<ServiceDefinition> d = RR_MAKE_SHARED<ServiceDefinition>();
            try
            {
                d->FromString(r->items[i]->text);
            }
            catch (std::exception& e)
            {
                Fail(std::string("invalid service definition: ") + e.what());
            }
            if (!names.insert(d->Name).second)
                Fail("duplicate service definition \"" + d->Name + "\"");
            // A document must not change a definition the codec already has: the decoded value would carry the
            // known type name with the layout of the document. The same definition is used as known.
            RR_SHARED_PTR<ServiceDefinition> known = TryFindKnownServiceDef(d->Name);
            if (known)
            {
                if (known->ToString() != d->ToString())
                    Fail("service definition \"" + d->Name + "\" differs from the known definition");
                continue;
            }
            // The value is unpacked by the service types of unpack_node, so a definition with the name of one of
            // them must not have another layout either
            if (unpack_node)
            {
                RR_SHARED_PTR<ServiceDefinition> registered;
                try
                {
                    if (unpack_node->IsServiceTypeRegistered(d->Name))
                    {
                        registered = unpack_node->GetServiceType(d->Name)->ServiceDef();
                    }
                }
                catch (std::exception&)
                {}
                if (registered && registered->ToString() != d->ToString())
                    Fail("service definition \"" + d->Name + "\" differs from the definition registered with the node");
            }
            doc_defs.push_back(d);
        }
        try
        {
            VerifyServiceDefinitions(AllDefs());
        }
        catch (std::exception& e)
        {
            Fail(std::string("invalid service definition: ") + e.what());
        }
    }

    // Root defs to embed: the definitions used, and the definitions they import
    std::vector<std::string> EmbeddedDefStrings() const
    {
        std::vector<RR_SHARED_PTR<ServiceDefinition> > out;
        std::vector<std::string> names = used_defs;
        for (size_t i = 0; i < names.size(); i++)
        {
            RR_SHARED_PTR<ServiceDefinition> d = TryFindServiceDef(names[i]);
            if (!d)
                continue;
            if (!TryFindByName(out, d->Name))
                out.push_back(d);
            BOOST_FOREACH (const std::string& imp, d->Imports)
            {
                if (std::find(names.begin(), names.end(), imp) == names.end())
                    names.push_back(imp);
            }
        }
        std::vector<std::string> s;
        BOOST_FOREACH (const RR_SHARED_PTR<ServiceDefinition>& d, out)
        {
            s.push_back(d->ToString());
        }
        return s;
    }
};

// Message profile

// The flags are those of message version 4. Each property of a header, entry, or element is present
// when its flag is set, so the flags can be derived from the properties present. A reader uses the
// stated flags. Robot Raconteur Core holds messages independently of the serialization version, and
// serializes version 2 only for messages with the version 2 flags, which a library that supports only
// version 2 cannot state. So where the flags are not stated, the reader uses the derived flags together
// with the version 2 flags, leaving out a _STR flag where only the matching _CODE property is present.
// The message can then be serialized as either version, since version 4 serialization recomputes the
// flags that depend on content. The writer writes every property whose flag is set, and states the
// flags only when they differ from the flags the reader would use, so that messages built by Robot
// Raconteur Core, which start with the version 2 flags, are written without flags.

// Header flags that have properties. UNRELIABLE has none, and MULTIPLE_ENTRIES is derived from the
// number of entries.
const uint8_t HeaderFlagsWithProperty = MessageFlags_ROUTING_INFO | MessageFlags_ENDPOINT_INFO | MessageFlags_PRIORITY |
                                        MessageFlags_META_INFO | MessageFlags_STRING_TABLE | MessageFlags_EXTENDED;
// Element flags that have properties: all but the unused 0x40
const uint8_t ElementFlagsWithProperty =
    MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE | MessageElementFlags_ELEMENT_NUMBER |
    MessageElementFlags_ELEMENT_TYPE_NAME_STR | MessageElementFlags_ELEMENT_TYPE_NAME_CODE |
    MessageElementFlags_META_INFO | MessageElementFlags_EXTENDED;
// Every entry flag has a property

// The version 2 flags, added by the reader where the flags are not stated
const uint8_t HeaderVersion2Flags = MessageFlags_Version2Compat;
const uint8_t EntryVersion2Flags = MessageEntryFlags_Version2Compat;

// The flags the reader uses for a header that does not state them, given the flags of the properties
// present, including MULTIPLE_ENTRIES when the number of entries is not one
uint8_t HeaderReaderFlags(uint8_t present) { return static_cast<uint8_t>(present | HeaderVersion2Flags); }

// The flags the reader uses for an entry that does not state them
uint8_t EntryReaderFlags(uint8_t present)
{
    uint8_t d = static_cast<uint8_t>(present | EntryVersion2Flags);
    if ((present & MessageEntryFlags_SERVICE_PATH_CODE) && !(present & MessageEntryFlags_SERVICE_PATH_STR))
        d &= static_cast<uint8_t>(~MessageEntryFlags_SERVICE_PATH_STR);
    if ((present & MessageEntryFlags_MEMBER_NAME_CODE) && !(present & MessageEntryFlags_MEMBER_NAME_STR))
        d &= static_cast<uint8_t>(~MessageEntryFlags_MEMBER_NAME_STR);
    return d;
}

// The flags the reader uses for an element that does not state them: ELEMENT_NUMBER takes the place of
// ELEMENT_NAME_STR for a numbered element
uint8_t ElementReaderFlags(uint8_t present)
{
    uint8_t d =
        static_cast<uint8_t>(present | MessageElementFlags_ELEMENT_TYPE_NAME_STR | MessageElementFlags_META_INFO);
    bool name_code_only =
        (present & MessageElementFlags_ELEMENT_NAME_CODE) && !(present & MessageElementFlags_ELEMENT_NAME_STR);
    if (!(present & MessageElementFlags_ELEMENT_NUMBER) && !name_code_only)
        d |= MessageElementFlags_ELEMENT_NAME_STR;
    if ((present & MessageElementFlags_ELEMENT_TYPE_NAME_CODE) &&
        !(present & MessageElementFlags_ELEMENT_TYPE_NAME_STR))
        d &= static_cast<uint8_t>(~MessageElementFlags_ELEMENT_TYPE_NAME_STR);
    return d;
}

bool IsSentElementType(int64_t t)
{
    return (t >= 0 && t <= 14) || (t >= 101 && t <= 103) || (t >= 108 && t <= 111) || (t >= 115 && t <= 117);
}

class JsonMessageCodec
{
  public:
    JsonMessageCodec(JsonCodecContext& ctx) : ctx(ctx) {}

    JsonCodecContext& ctx;

    // Writing

    static std::string ExtendedToBase64(const std::vector<uint8_t>& e)
    {
        if (e.empty())
            return std::string();
        return Base64Encode(&e[0], e.size());
    }

    void WriteString(JsonWriter& w, const char* key, const MessageStringPtr& s) const
    {
        w.key(key);
        boost::string_ref r = s.str();
        try
        {
            w.value_string(r.data(), r.size());
        }
        catch (JsonError&)
        {
            ctx.Fail(std::string("\"") + key + "\" is not valid UTF-8");
        }
    }

    void WriteUInt(JsonWriter& w, const char* key, uint64_t v)
    {
        w.key(key);
        w.value_number_text(FormatUnsigned(v));
    }

    void WriteMessage(JsonWriter& w, const RR_INTRUSIVE_PTR<Message>& m)
    {
        if (!m || !m->header)
            ctx.Fail("message is null");
        w.begin_object();
        w.key("Header");
        {
            PathGuard g(ctx.path, "Header");
            WriteHeader(w, m->header, m->entries.size());
        }
        w.key("Entries");
        w.begin_array();
        for (size_t i = 0; i < m->entries.size(); i++)
        {
            PathGuard g(ctx.path, "Entries");
            PathGuard g2(ctx.path, i);
            WriteEntry(w, m->entries[i]);
        }
        w.end_array();
        w.end_object();
    }

    void WriteHeader(JsonWriter& w, const RR_INTRUSIVE_PTR<MessageHeader>& h, size_t entry_count)
    {
        uint8_t f = h->MessageFlags;
        // Every property whose flag is set is written, even when empty
        bool routing = (f & MessageFlags_ROUTING_INFO) != 0;
        bool endpoint = (f & MessageFlags_ENDPOINT_INFO) != 0;
        bool priority = (f & MessageFlags_PRIORITY) != 0;
        bool meta = (f & MessageFlags_META_INFO) != 0;
        bool st = (f & MessageFlags_STRING_TABLE) != 0;
        bool ext = (f & MessageFlags_EXTENDED) != 0;
        uint8_t present = static_cast<uint8_t>(f & HeaderFlagsWithProperty);
        if (entry_count != 1)
            present |= MessageFlags_MULTIPLE_ENTRIES;

        w.begin_object();
        if (HeaderReaderFlags(present) != f)
            WriteUInt(w, "MessageFlags", f);
        if (routing)
        {
            w.key("SenderNodeID");
            w.value_string(h->SenderNodeID.ToString());
            w.key("ReceiverNodeID");
            w.value_string(h->ReceiverNodeID.ToString());
            WriteString(w, "SenderNodeName", h->SenderNodeName);
            WriteString(w, "ReceiverNodeName", h->ReceiverNodeName);
        }
        if (endpoint)
        {
            WriteUInt(w, "SenderEndpoint", h->SenderEndpoint);
            WriteUInt(w, "ReceiverEndpoint", h->ReceiverEndpoint);
        }
        if (priority)
            WriteUInt(w, "Priority", h->Priority);
        if (meta)
        {
            WriteString(w, "MetaData", h->MetaData);
            WriteUInt(w, "MessageID", h->MessageID);
            WriteUInt(w, "MessageResID", h->MessageResID);
        }
        if (st)
        {
            w.key("StringTable");
            w.begin_array();
            for (size_t i = 0; i < h->StringTable.size(); i++)
            {
                w.begin_object();
                WriteUInt(w, "Code", h->StringTable[i].get<0>());
                WriteString(w, "Value", h->StringTable[i].get<1>());
                w.end_object();
            }
            w.end_array();
        }
        if (ext)
        {
            w.key("Extended");
            w.value_string(ExtendedToBase64(h->Extended));
        }
        w.end_object();
    }

    void WriteEntry(JsonWriter& w, const RR_INTRUSIVE_PTR<MessageEntry>& e)
    {
        if (!e)
            ctx.Fail("message entry is null");
        uint8_t f = e->EntryFlags;
        // An entry has a service path and a member name, as the string or its code
        if (!(f & (MessageEntryFlags_SERVICE_PATH_STR | MessageEntryFlags_SERVICE_PATH_CODE)))
            ctx.Fail("message entry has no service path");
        if (!(f & (MessageEntryFlags_MEMBER_NAME_STR | MessageEntryFlags_MEMBER_NAME_CODE)))
            ctx.Fail("message entry has no member name");
        // Every property whose flag is set is written, even when empty
        w.begin_object();
        if (EntryReaderFlags(f) != f)
            WriteUInt(w, "EntryFlags", f);
        WriteUInt(w, "EntryType", static_cast<uint16_t>(e->EntryType));
        if (f & MessageEntryFlags_SERVICE_PATH_STR)
            WriteString(w, "ServicePath", e->ServicePath);
        if (f & MessageEntryFlags_SERVICE_PATH_CODE)
            WriteUInt(w, "ServicePathCode", e->ServicePathCode);
        if (f & MessageEntryFlags_MEMBER_NAME_STR)
            WriteString(w, "MemberName", e->MemberName);
        if (f & MessageEntryFlags_MEMBER_NAME_CODE)
            WriteUInt(w, "MemberNameCode", e->MemberNameCode);
        if (f & MessageEntryFlags_REQUEST_ID)
            WriteUInt(w, "RequestID", e->RequestID);
        if (f & MessageEntryFlags_ERROR)
            WriteUInt(w, "Error", static_cast<uint16_t>(e->Error));
        if (f & MessageEntryFlags_META_INFO)
            WriteString(w, "MetaData", e->MetaData);
        if (f & MessageEntryFlags_EXTENDED)
        {
            w.key("Extended");
            w.value_string(ExtendedToBase64(e->Extended));
        }
        w.key("Elements");
        w.begin_array();
        for (size_t i = 0; i < e->elements.size(); i++)
        {
            PathGuard g(ctx.path, "Elements");
            PathGuard g2(ctx.path, i);
            WriteElement(w, e->elements[i]);
        }
        w.end_array();
        w.end_object();
    }

    void WriteElement(JsonWriter& w, const ElementPtr& el)
    {
        if (!el)
            ctx.Fail("message element is null");
        uint8_t f = el->ElementFlags;
        DataPtr d = el->GetData();
        DataTypes dt = d ? d->GetTypeID() : DataTypes_void_t;
        NestedPtr n;
        if (IsNestedType(dt))
            n = rr_cast<MessageElementNestedElementList>(d);

        // The type name the element is serialized with, as UpdateData() sets it
        MessageStringPtr type_name = el->ElementTypeName;
        if (n && !(f & MessageElementFlags_ELEMENT_TYPE_NAME_CODE))
            type_name = n->TypeName;
        if (!n && !(f & MessageElementFlags_ELEMENT_TYPE_NAME_CODE))
            type_name = MessageStringPtr("");

        // An element has a name or a number, at least one and not both, or readers reject it
        if (!(f & (MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE |
                   MessageElementFlags_ELEMENT_NUMBER)))
            ctx.Fail("message element has neither a name nor a number");
        if ((f & (MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE)) &&
            (f & MessageElementFlags_ELEMENT_NUMBER))
            ctx.Fail("message element has both a name and a number");

        // Every property whose flag is set is written, even when empty
        w.begin_object();
        if (ElementReaderFlags(static_cast<uint8_t>(f & ElementFlagsWithProperty)) != f)
            WriteUInt(w, "ElementFlags", f);
        if (f & MessageElementFlags_ELEMENT_NAME_STR)
            WriteString(w, "ElementName", el->ElementName);
        if (f & MessageElementFlags_ELEMENT_NAME_CODE)
            WriteUInt(w, "ElementNameCode", el->ElementNameCode);
        if (f & MessageElementFlags_ELEMENT_NUMBER)
        {
            w.key("ElementNumber");
            w.value_number_text(FormatSigned(el->ElementNumber));
        }
        WriteUInt(w, "ElementType", static_cast<uint16_t>(dt));
        if (f & MessageElementFlags_ELEMENT_TYPE_NAME_STR)
            WriteString(w, "ElementTypeName", type_name);
        if (f & MessageElementFlags_ELEMENT_TYPE_NAME_CODE)
            WriteUInt(w, "ElementTypeNameCode", el->ElementTypeNameCode);
        if (f & MessageElementFlags_META_INFO)
            WriteString(w, "MetaData", el->MetaData);
        if (f & MessageElementFlags_EXTENDED)
        {
            w.key("Extended");
            w.value_string(ExtendedToBase64(el->Extended));
        }
        w.key("Data");
        PathGuard g(ctx.path, "Data");
        if (dt == DataTypes_void_t)
        {
            w.value_null();
        }
        else if (dt == DataTypes_string_t)
        {
            RR_INTRUSIVE_PTR<RRArray<char> > s = rr_cast<RRArray<char> >(d);
            try
            {
                w.value_string(static_cast<const char*>(s->void_ptr()), s->size());
            }
            catch (JsonError&)
            {
                ctx.Fail("string is not valid UTF-8");
            }
        }
        else if (IsNumericType(dt))
        {
            RR_INTRUSIVE_PTR<RRBaseArray> a = rr_cast<RRBaseArray>(d);
            if (ctx.UseB64(a->size()))
                ctx.WriteB64Envelope(w, ctx.ArrayToBase64(dt, a));
            else
                ctx.WriteNumberArray(w, dt, a);
        }
        else if (n)
        {
            w.begin_array();
            for (size_t i = 0; i < n->Elements.size(); i++)
            {
                PathGuard g2(ctx.path, i);
                WriteElement(w, n->Elements[i]);
            }
            w.end_array();
        }
        else
        {
            ctx.Fail("element type " + FormatSigned(static_cast<int64_t>(dt)) + " cannot be written");
        }
        w.end_object();
    }

    // Reading

    void CheckKeys(const JsonValue& v, const char* const* allowed) const
    {
        if (!v.is_object())
            ctx.Fail(std::string("expected object, found ") + JsonKindName(v.kind));
        for (size_t i = 0; i < v.members.size(); i++)
        {
            bool ok = false;
            for (const char* const* a = allowed; *a; ++a)
            {
                if (v.members[i].first == *a)
                {
                    ok = true;
                    break;
                }
            }
            if (!ok)
                ctx.Fail("unknown property \"" + v.members[i].first + "\"");
        }
    }

    template <typename T>
    bool ReadUIntProp(const JsonValue& v, const char* key, T& out)
    {
        const JsonValue* p = v.find(key);
        if (!p)
            return false;
        PathGuard g(ctx.path, key);
        out = ctx.ReadUnsigned<T>(*p, false);
        return true;
    }

    bool ReadStringProp(const JsonValue& v, const char* key, MessageStringPtr& out)
    {
        const JsonValue* p = v.find(key);
        if (!p)
            return false;
        if (!p->is_string())
        {
            PathGuard g(ctx.path, key);
            ctx.Fail("expected string");
        }
        out = MessageStringPtr(p->text);
        return true;
    }

    bool ReadExtendedProp(const JsonValue& v, std::vector<uint8_t>& out)
    {
        const JsonValue* p = v.find("Extended");
        if (!p)
            return false;
        PathGuard g(ctx.path, "Extended");
        if (!p->is_string())
            ctx.Fail("expected base64 string");
        std::vector<unsigned char> b;
        try
        {
            Base64Decode(p->text, b);
        }
        catch (JsonError& e)
        {
            ctx.Fail(e.what());
        }
        out.assign(b.begin(), b.end());
        return true;
    }

    NodeID ReadNodeID(const JsonValue& v, const char* key)
    {
        PathGuard g(ctx.path, key);
        if (!v.is_string())
            ctx.Fail("NodeID must be a string");
        const std::string& s = v.text;
        // UUID with or without braces
        std::string u = s;
        if (s.size() == 38 && s[0] == '{' && s[37] == '}')
            u = s.substr(1, 36);
        bool ok = u.size() == 36;
        for (size_t i = 0; ok && i < u.size(); i++)
        {
            char c = u[i];
            if (i == 8 || i == 13 || i == 18 || i == 23)
                ok = c == '-';
            else
                ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        }
        if (!ok)
            ctx.Fail("invalid NodeID \"" + s + "\"");
        return NodeID(u);
    }

    RR_INTRUSIVE_PTR<Message> ReadMessage(const JsonValue& v)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const char* const keys[] = {"Header", "Entries", NULL};
        CheckKeys(v, keys);
        const JsonValue* hv = v.find("Header");
        const JsonValue* ev = v.find("Entries");
        if (!hv || !ev)
            ctx.Fail("message must have \"Header\" and \"Entries\"");
        if (!ev->is_array())
            ctx.Fail("\"Entries\" must be an array");
        RR_INTRUSIVE_PTR<Message> m = CreateMessage();
        {
            PathGuard g(ctx.path, "Header");
            m->header = ReadHeader(*hv, ev->items.size());
        }
        for (size_t i = 0; i < ev->items.size(); i++)
        {
            PathGuard g(ctx.path, "Entries");
            PathGuard g2(ctx.path, i);
            m->entries.push_back(ReadEntry(*ev->items[i]));
        }
        return m;
    }

    RR_INTRUSIVE_PTR<MessageHeader> ReadHeader(const JsonValue& v, size_t entry_count)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const char* const keys[] = {"MessageFlags",     "SenderNodeID",
                                           "ReceiverNodeID",   "SenderNodeName",
                                           "ReceiverNodeName", "SenderEndpoint",
                                           "ReceiverEndpoint", "Priority",
                                           "MetaData",         "MessageID",
                                           "MessageResID",     "StringTable",
                                           "Extended",         NULL};
        CheckKeys(v, keys);
        RR_INTRUSIVE_PTR<MessageHeader> h = CreateMessageHeader();
        uint8_t present = 0;
        const JsonValue* p = NULL;
        if ((p = v.find("SenderNodeID")))
        {
            h->SenderNodeID = ReadNodeID(*p, "SenderNodeID");
            present |= MessageFlags_ROUTING_INFO;
        }
        if ((p = v.find("ReceiverNodeID")))
        {
            h->ReceiverNodeID = ReadNodeID(*p, "ReceiverNodeID");
            present |= MessageFlags_ROUTING_INFO;
        }
        if (ReadStringProp(v, "SenderNodeName", h->SenderNodeName))
            present |= MessageFlags_ROUTING_INFO;
        if (ReadStringProp(v, "ReceiverNodeName", h->ReceiverNodeName))
            present |= MessageFlags_ROUTING_INFO;
        if (ReadUIntProp(v, "SenderEndpoint", h->SenderEndpoint))
            present |= MessageFlags_ENDPOINT_INFO;
        if (ReadUIntProp(v, "ReceiverEndpoint", h->ReceiverEndpoint))
            present |= MessageFlags_ENDPOINT_INFO;
        if (ReadUIntProp(v, "Priority", h->Priority))
            present |= MessageFlags_PRIORITY;
        if (ReadStringProp(v, "MetaData", h->MetaData))
            present |= MessageFlags_META_INFO;
        if (ReadUIntProp(v, "MessageID", h->MessageID))
            present |= MessageFlags_META_INFO;
        if (ReadUIntProp(v, "MessageResID", h->MessageResID))
            present |= MessageFlags_META_INFO;
        if ((p = v.find("StringTable")))
        {
            PathGuard g(ctx.path, "StringTable");
            if (!p->is_array())
                ctx.Fail("\"StringTable\" must be an array");
            for (size_t i = 0; i < p->items.size(); i++)
            {
                PathGuard g2(ctx.path, i);
                // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
                static const char* const st_keys[] = {"Code", "Value", NULL};
                const JsonValue& sv = *p->items[i];
                CheckKeys(sv, st_keys);
                uint32_t code = 0;
                MessageStringPtr value;
                if (!ReadUIntProp(sv, "Code", code) || !ReadStringProp(sv, "Value", value))
                    ctx.Fail("string table entry must have \"Code\" and \"Value\"");
                h->StringTable.push_back(boost::make_tuple(code, value));
            }
            present |= MessageFlags_STRING_TABLE;
        }
        if (ReadExtendedProp(v, h->Extended))
            present |= MessageFlags_EXTENDED;
        if (entry_count != 1)
            present |= MessageFlags_MULTIPLE_ENTRIES;

        uint8_t flags = 0;
        if (ReadUIntProp(v, "MessageFlags", flags))
        {
            // Stated flags must call for the properties present
            uint8_t props = present & static_cast<uint8_t>(~MessageFlags_MULTIPLE_ENTRIES);
            if ((props & flags) != props)
                ctx.Fail("\"MessageFlags\" do not include the flags of the properties present");
            h->MessageFlags = flags;
        }
        else
        {
            h->MessageFlags = HeaderReaderFlags(present);
        }
        return h;
    }

    RR_INTRUSIVE_PTR<MessageEntry> ReadEntry(const JsonValue& v)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const char* const keys[] = {"EntryFlags", "EntryType",      "ServicePath", "ServicePathCode",
                                           "MemberName", "MemberNameCode", "RequestID",   "Error",
                                           "MetaData",   "Extended",       "Elements",    NULL};
        CheckKeys(v, keys);
        RR_INTRUSIVE_PTR<MessageEntry> e = CreateMessageEntry();
        uint8_t present = 0;
        uint16_t et = 0;
        if (!ReadUIntProp(v, "EntryType", et))
            ctx.Fail("message entry must have \"EntryType\"");
        e->EntryType = static_cast<MessageEntryType>(et);
        if (ReadStringProp(v, "ServicePath", e->ServicePath))
            present |= MessageEntryFlags_SERVICE_PATH_STR;
        if (ReadUIntProp(v, "ServicePathCode", e->ServicePathCode))
            present |= MessageEntryFlags_SERVICE_PATH_CODE;
        if (ReadStringProp(v, "MemberName", e->MemberName))
            present |= MessageEntryFlags_MEMBER_NAME_STR;
        if (ReadUIntProp(v, "MemberNameCode", e->MemberNameCode))
            present |= MessageEntryFlags_MEMBER_NAME_CODE;
        if (ReadUIntProp(v, "RequestID", e->RequestID))
            present |= MessageEntryFlags_REQUEST_ID;
        uint16_t err = 0;
        if (ReadUIntProp(v, "Error", err))
            present |= MessageEntryFlags_ERROR;
        e->Error = static_cast<MessageErrorType>(err);
        if (ReadStringProp(v, "MetaData", e->MetaData))
            present |= MessageEntryFlags_META_INFO;
        if (ReadExtendedProp(v, e->Extended))
            present |= MessageEntryFlags_EXTENDED;
        if (!(present & (MessageEntryFlags_SERVICE_PATH_STR | MessageEntryFlags_SERVICE_PATH_CODE)))
            ctx.Fail("message entry must have \"ServicePath\" or \"ServicePathCode\"");
        if (!(present & (MessageEntryFlags_MEMBER_NAME_STR | MessageEntryFlags_MEMBER_NAME_CODE)))
            ctx.Fail("message entry must have \"MemberName\" or \"MemberNameCode\"");
        uint8_t flags = 0;
        if (ReadUIntProp(v, "EntryFlags", flags))
        {
            if ((present & flags) != present)
                ctx.Fail("\"EntryFlags\" do not include the flags of the properties present");
            e->EntryFlags = flags;
        }
        else
        {
            e->EntryFlags = EntryReaderFlags(present);
        }

        const JsonValue* ev = v.find("Elements");
        if (!ev)
            ctx.Fail("message entry must have \"Elements\"");
        PathGuard g(ctx.path, "Elements");
        if (!ev->is_array())
            ctx.Fail("\"Elements\" must be an array");
        for (size_t i = 0; i < ev->items.size(); i++)
        {
            PathGuard g2(ctx.path, i);
            e->elements.push_back(ReadElement(*ev->items[i]));
        }
        return e;
    }

    ElementPtr ReadElement(const JsonValue& v)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
        static const char* const keys[] = {
            "ElementFlags",        "ElementName", "ElementNameCode", "ElementNumber", "ElementType", "ElementTypeName",
            "ElementTypeNameCode", "MetaData",    "Extended",        "Data",          NULL};
        CheckKeys(v, keys);
        ElementPtr el = CreateMessageElement();
        uint8_t present = 0;
        if (v.find("ElementName") && v.find("ElementNumber"))
            ctx.Fail("message element must not have both \"ElementName\" and \"ElementNumber\"");
        if (ReadStringProp(v, "ElementName", el->ElementName))
            present |= MessageElementFlags_ELEMENT_NAME_STR;
        else
            el->ElementName = MessageStringPtr("");
        if (ReadUIntProp(v, "ElementNameCode", el->ElementNameCode))
            present |= MessageElementFlags_ELEMENT_NAME_CODE;
        const JsonValue* p = NULL;
        if ((p = v.find("ElementNumber")))
        {
            PathGuard g(ctx.path, "ElementNumber");
            el->ElementNumber = ctx.ReadSigned<int32_t>(*p, false);
            present |= MessageElementFlags_ELEMENT_NUMBER;
        }
        if (!(present & (MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE |
                         MessageElementFlags_ELEMENT_NUMBER)))
            ctx.Fail("message element must have \"ElementName\", \"ElementNameCode\" or \"ElementNumber\"");
        const JsonValue* tv = v.find("ElementType");
        if (!tv)
            ctx.Fail("message element must have \"ElementType\"");
        uint16_t type_code = 0;
        {
            PathGuard g(ctx.path, "ElementType");
            type_code = ctx.ReadUnsigned<uint16_t>(*tv, false);
            if (!IsSentElementType(type_code))
                ctx.Fail("element type " + FormatUnsigned(type_code) + " is not sent in messages");
        }
        DataTypes dt = static_cast<DataTypes>(type_code);
        if (ReadStringProp(v, "ElementTypeName", el->ElementTypeName))
            present |= MessageElementFlags_ELEMENT_TYPE_NAME_STR;
        if (ReadUIntProp(v, "ElementTypeNameCode", el->ElementTypeNameCode))
            present |= MessageElementFlags_ELEMENT_TYPE_NAME_CODE;
        if (ReadStringProp(v, "MetaData", el->MetaData))
            present |= MessageElementFlags_META_INFO;
        if (ReadExtendedProp(v, el->Extended))
            present |= MessageElementFlags_EXTENDED;
        uint8_t flags = 0;
        if (ReadUIntProp(v, "ElementFlags", flags))
        {
            if ((present & flags) != present)
                ctx.Fail("\"ElementFlags\" do not include the flags of the properties present");
            el->ElementFlags = flags;
        }
        else
        {
            el->ElementFlags = ElementReaderFlags(present);
        }
        // Same rule as the binary reader: an element has a name (string or code) or a number, not both
        if ((el->ElementFlags & (MessageElementFlags_ELEMENT_NAME_STR | MessageElementFlags_ELEMENT_NAME_CODE)) &&
            (el->ElementFlags & MessageElementFlags_ELEMENT_NUMBER))
            ctx.Fail("\"ElementFlags\" must not have both a name flag and the ELEMENT_NUMBER flag");

        const JsonValue* dv = v.find("Data");
        if (!dv)
            ctx.Fail("message element must have \"Data\"");
        PathGuard g(ctx.path, "Data");
        if (dt == DataTypes_void_t)
        {
            if (!dv->is_null())
                ctx.Fail("\"Data\" of a void element must be null");
            el->SetData(DataPtr());
        }
        else if (dt == DataTypes_string_t)
        {
            if (!dv->is_string())
                ctx.Fail("\"Data\" of a string element must be a string");
            el->SetData(stringToRRArray(dv->text));
        }
        else if (IsNumericType(dt))
        {
            if (dv->is_object())
            {
                for (size_t i = 0; i < dv->members.size(); i++)
                {
                    const std::string& k = dv->members[i].first;
                    if (!IsEnvelopeKey(k))
                        ctx.Fail("object mixes envelope properties starting with \"$\" with other properties");
                    if (k == "$value" || k == "$type" || k == "$schema" || k == ROBDEF_KEY)
                        ctx.Fail("\"" + k + "\" is not allowed in message element \"Data\"");
                }
                const JsonValue* b = dv->find("$b64value");
                if (!b)
                    ctx.Fail("\"Data\" envelope must have \"$b64value\"");
                PathGuard g2(ctx.path, "$b64value");
                el->SetData(ctx.Base64ToArray(*b, dt, 1));
            }
            else
            {
                el->SetData(ctx.ReadNumberArray(*dv, dt));
            }
        }
        else
        {
            if (!dv->is_array())
                ctx.Fail("\"Data\" of a nested element must be an array of elements");
            ElementVec children;
            children.reserve(dv->items.size());
            for (size_t i = 0; i < dv->items.size(); i++)
            {
                PathGuard g2(ctx.path, i);
                children.push_back(ReadElement(*dv->items[i]));
            }
            el->SetData(CreateMessageElementNestedElementList(dt, el->ElementTypeName, children));
        }
        return el;
    }
};

// Parsing helpers

void ReadAll(std::istream& in, std::string& out)
{
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (in.bad())
        throw InvalidArgumentException("Error reading JSON stream");
}

void ParseJson(JsonDocument& doc, boost::string_ref json)
{
    try
    {
        doc.parse(json.data(), json.size());
    }
    catch (JsonError& e)
    {
        throw InvalidArgumentException(e.what());
    }
}

const char* MessageTypeName(int which)
{
    switch (which)
    {
    case 0:
        return "$message";
    case 1:
        return "$messageentry";
    default:
        return "$messageelement";
    }
}

} // namespace
} // namespace detail

using namespace detail;
using namespace detail::json;

JsonCodec::JsonCodec() : impl(RR_MAKE_SHARED<JsonCodec_impl>()) {}

JsonCodec::JsonCodec(const RR_SHARED_PTR<RobotRaconteurNode>& node) : impl(RR_MAKE_SHARED<JsonCodec_impl>())
{
    impl->node = node;
}

JsonCodec::~JsonCodec() {}

JsonCodec::JsonCodec(const JsonCodec& other) : impl(RR_MAKE_SHARED<JsonCodec_impl>(*other.impl)) {}

JsonCodec& JsonCodec::operator=(const JsonCodec& other)
{
    if (this != &other)
        impl = RR_MAKE_SHARED<JsonCodec_impl>(*other.impl);
    return *this;
}

void JsonCodec::AddServiceDefinition(const RR_SHARED_PTR<ServiceDefinition>& def)
{
    if (!def)
        throw InvalidArgumentException("Service definition must not be null");
    for (size_t i = 0; i < impl->defs.size(); i++)
    {
        if (impl->defs[i]->Name == def->Name)
        {
            impl->defs[i] = def;
            return;
        }
    }
    impl->defs.push_back(def);
}

void JsonCodec::AddServiceDefinitions(const std::vector<RR_SHARED_PTR<ServiceDefinition> >& defs)
{
    BOOST_FOREACH (const RR_SHARED_PTR<ServiceDefinition>& d, defs)
    {
        AddServiceDefinition(d);
    }
}

void JsonCodec::SetUseBase64(bool use_base64) { impl->use_b64 = use_base64; }
bool JsonCodec::GetUseBase64() const { return impl->use_b64; }
void JsonCodec::SetBase64ArrayLengthThreshold(int32_t threshold)
{
    impl->b64_array_length_threshold = threshold < 0 ? -1 : threshold;
}
int32_t JsonCodec::GetBase64ArrayLengthThreshold() const { return impl->b64_array_length_threshold; }
void JsonCodec::SetIndent(int32_t indent) { impl->indent = indent < 0 ? -1 : indent; }
int32_t JsonCodec::GetIndent() const { return impl->indent; }
void JsonCodec::SetEmbedServiceDefinitions(bool embed) { impl->embed_defs = embed; }
bool JsonCodec::GetEmbedServiceDefinitions() const { return impl->embed_defs; }
void JsonCodec::SetUseEmbeddedServiceDefinitions(bool use) { impl->use_doc_defs = use; }
bool JsonCodec::GetUseEmbeddedServiceDefinitions() const { return impl->use_doc_defs; }

// Values

std::string JsonCodec::EncodeDocument(const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type)
{
    std::ostringstream os;
    EncodeDocument(os, el, type);
    return os.str();
}

void JsonCodec::EncodeDocument(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type)
{
    if (!el)
        throw InvalidArgumentException("Element must not be null");
    JsonCodecContext ctx(*impl);
    try
    {
        RR_SHARED_PTR<TypeDefinition> t = ctx.ParseTypeString(type.to_string());
        std::string type_str = ctx.TypeToString(*t);
        std::string schema = JSON_SCHEMA_URI;
        std::vector<std::string> robdefs;
        EnvelopeHeader hdr;
        hdr.schema = &schema;
        hdr.type = &type_str;
        if (impl->embed_defs)
        {
            // Dry run to find the service definitions used, including by varvalues
            std::ostringstream dry;
            JsonWriter dw(dry, -1);
            ctx.WriteValue(dw, el, *t, &hdr);
            robdefs = ctx.EmbeddedDefStrings();
            // Left out when no definitions are needed, as the Python codec does
            if (!robdefs.empty())
                hdr.robdefs = &robdefs;
        }
        JsonWriter w(out, impl->indent);
        ctx.WriteValue(w, el, *t, &hdr);
    }
    catch (JsonError& e)
    {
        throw InvalidArgumentException(e.what());
    }
}

static RR_INTRUSIVE_PTR<MessageElement> DecodeDocumentWithNode(const JsonCodec_impl& impl, boost::string_ref json,
                                                               std::string& type_out, boost::string_ref element_name,
                                                               const RR_SHARED_PTR<RobotRaconteurNode>& unpack_node)
{
    JsonDocument doc;
    ParseJson(doc, json);
    const JsonValue& root = doc.root();
    JsonCodecContext ctx(impl);
    ctx.input_size = json.size();
    ctx.unpack_node = unpack_node;
    if (!root.is_object() || !IsEnvelope(root))
        ctx.Fail("document root must be an envelope with \"$type\"");
    const JsonValue* tv = root.find("$type");
    if (!tv || !tv->is_string())
        ctx.Fail("document root must have a \"$type\" string");
    ctx.CheckSchema(root);
    if (tv->text == "$message" || tv->text == "$messageentry" || tv->text == "$messageelement")
        ctx.Fail("document holds a \"" + tv->text +
                 "\" of the JSON Message Profile; use DecodeMessage(), DecodeMessageEntry() or "
                 "DecodeMessageElement()");
    ctx.LoadEmbeddedDefs(root);
    RR_SHARED_PTR<TypeDefinition> t;
    {
        PathGuard g(ctx.path, "$type");
        t = ctx.ParseTypeString(tv->text);
    }
    Unwrapped u = ctx.Unwrap(root, NULL, true);
    DataPtr d;
    if (u.b64)
    {
        PathGuard g(ctx.path, "$b64value");
        d = ctx.ReadBase64Value(*u.b64, *t);
    }
    else
    {
        PathGuard g(ctx.path, "$value");
        d = ctx.ReadPlain(*u.plain, *t);
    }
    type_out = ctx.TypeToString(*t);
    return JsonCodecContext::MakeNamed(element_name.to_string(), d);
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeDocument(boost::string_ref json, std::string& type_out,
                                                           boost::string_ref element_name)
{
    return DecodeDocumentWithNode(*impl, json, type_out, element_name, RR_SHARED_PTR<RobotRaconteurNode>());
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeDocumentToUnpack(boost::string_ref json, std::string& type_out)
{
    // The node of the codec is already searched for known definitions
    RR_SHARED_PTR<RobotRaconteurNode> unpack_node;
    if (!impl->node)
        unpack_node = GetPackingNode();
    return DecodeDocumentWithNode(*impl, json, type_out, "value", unpack_node);
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeDocumentToUnpack(std::istream& in, std::string& type_out)
{
    std::string s;
    ReadAll(in, s);
    return DecodeDocumentToUnpack(boost::string_ref(s), type_out);
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeDocument(std::istream& in, std::string& type_out,
                                                           boost::string_ref element_name)
{
    std::string s;
    ReadAll(in, s);
    return DecodeDocument(boost::string_ref(s), type_out, element_name);
}

std::string JsonCodec::EncodeValue(const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type)
{
    std::ostringstream os;
    EncodeValue(os, el, type);
    return os.str();
}

void JsonCodec::EncodeValue(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type)
{
    if (!el)
        throw InvalidArgumentException("Element must not be null");
    JsonCodecContext ctx(*impl);
    try
    {
        RR_SHARED_PTR<TypeDefinition> t = ctx.ParseTypeString(type.to_string());
        JsonWriter w(out, impl->indent);
        ctx.WriteValue(w, el, *t, NULL);
    }
    catch (JsonError& e)
    {
        throw InvalidArgumentException(e.what());
    }
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeValue(boost::string_ref json, boost::string_ref type,
                                                        boost::string_ref element_name)
{
    JsonDocument doc;
    ParseJson(doc, json);
    JsonCodecContext ctx(*impl);
    ctx.input_size = json.size();
    RR_SHARED_PTR<TypeDefinition> t = ctx.ParseTypeString(type.to_string());
    DataPtr d = ctx.ReadValue(doc.root(), *t);
    return JsonCodecContext::MakeNamed(element_name.to_string(), d);
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeValue(std::istream& in, boost::string_ref type,
                                                        boost::string_ref element_name)
{
    std::string s;
    ReadAll(in, s);
    return DecodeValue(boost::string_ref(s), type, element_name);
}

// Unpacked values

RR_SHARED_PTR<RobotRaconteurNode> JsonCodec::GetPackingNode() const
{
    if (impl->node)
        return impl->node;
    return RobotRaconteurNode::sp();
}

// Messages

namespace
{
void EncodeMessageDoc(const JsonCodec_impl& impl, std::ostream& out, int which, const RR_INTRUSIVE_PTR<Message>& m,
                      const RR_INTRUSIVE_PTR<MessageEntry>& me, const RR_INTRUSIVE_PTR<MessageElement>& el)
{
    JsonCodecContext ctx(impl);
    JsonMessageCodec mc(ctx);
    try
    {
        JsonWriter w(out, impl.indent);
        w.begin_object();
        w.key("$schema");
        w.value_string(JSON_SCHEMA_URI);
        w.key("$type");
        w.value_string(MessageTypeName(which));
        w.key("$value");
        PathGuard g(ctx.path, "$value");
        switch (which)
        {
        case 0:
            mc.WriteMessage(w, m);
            break;
        case 1:
            mc.WriteEntry(w, me);
            break;
        default:
            mc.WriteElement(w, el);
            break;
        }
        w.end_object();
    }
    catch (JsonError& e)
    {
        throw InvalidArgumentException(e.what());
    }
}

const JsonValue& DecodeMessageRoot(JsonCodecContext& ctx, const JsonDocument& doc, int which)
{
    const JsonValue& root = doc.root();
    if (!root.is_object() || !IsEnvelope(root))
        ctx.Fail("document root must be an envelope with \"$type\"");
    const JsonValue* tv = root.find("$type");
    if (!tv || !tv->is_string())
        ctx.Fail("document root must have a \"$type\" string");
    ctx.CheckSchema(root);
    if (tv->text != MessageTypeName(which))
        ctx.Fail("expected document of type \"" + std::string(MessageTypeName(which)) + "\", found \"" + tv->text +
                 "\"");
    if (root.find("$b64value"))
        ctx.Fail("\"$b64value\" is not allowed for messages");
    Unwrapped u = ctx.Unwrap(root, NULL, true);
    return *u.plain;
}
} // namespace

std::string JsonCodec::EncodeMessage(const RR_INTRUSIVE_PTR<Message>& m)
{
    std::ostringstream os;
    EncodeMessage(os, m);
    return os.str();
}

void JsonCodec::EncodeMessage(std::ostream& out, const RR_INTRUSIVE_PTR<Message>& m)
{
    EncodeMessageDoc(*impl, out, 0, m, RR_INTRUSIVE_PTR<MessageEntry>(), RR_INTRUSIVE_PTR<MessageElement>());
}

std::string JsonCodec::EncodeMessageEntry(const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    std::ostringstream os;
    EncodeMessageEntry(os, m);
    return os.str();
}

void JsonCodec::EncodeMessageEntry(std::ostream& out, const RR_INTRUSIVE_PTR<MessageEntry>& m)
{
    EncodeMessageDoc(*impl, out, 1, RR_INTRUSIVE_PTR<Message>(), m, RR_INTRUSIVE_PTR<MessageElement>());
}

std::string JsonCodec::EncodeMessageElement(const RR_INTRUSIVE_PTR<MessageElement>& m)
{
    std::ostringstream os;
    EncodeMessageElement(os, m);
    return os.str();
}

void JsonCodec::EncodeMessageElement(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& m)
{
    EncodeMessageDoc(*impl, out, 2, RR_INTRUSIVE_PTR<Message>(), RR_INTRUSIVE_PTR<MessageEntry>(), m);
}

RR_INTRUSIVE_PTR<Message> JsonCodec::DecodeMessage(boost::string_ref json)
{
    JsonDocument doc;
    ParseJson(doc, json);
    JsonCodecContext ctx(*impl);
    ctx.input_size = json.size();
    JsonMessageCodec mc(ctx);
    const JsonValue& v = DecodeMessageRoot(ctx, doc, 0);
    PathGuard g(ctx.path, "$value");
    return mc.ReadMessage(v);
}

RR_INTRUSIVE_PTR<Message> JsonCodec::DecodeMessage(std::istream& in)
{
    std::string s;
    ReadAll(in, s);
    return DecodeMessage(boost::string_ref(s));
}

RR_INTRUSIVE_PTR<MessageEntry> JsonCodec::DecodeMessageEntry(boost::string_ref json)
{
    JsonDocument doc;
    ParseJson(doc, json);
    JsonCodecContext ctx(*impl);
    ctx.input_size = json.size();
    JsonMessageCodec mc(ctx);
    const JsonValue& v = DecodeMessageRoot(ctx, doc, 1);
    PathGuard g(ctx.path, "$value");
    return mc.ReadEntry(v);
}

RR_INTRUSIVE_PTR<MessageEntry> JsonCodec::DecodeMessageEntry(std::istream& in)
{
    std::string s;
    ReadAll(in, s);
    return DecodeMessageEntry(boost::string_ref(s));
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeMessageElement(boost::string_ref json)
{
    JsonDocument doc;
    ParseJson(doc, json);
    JsonCodecContext ctx(*impl);
    ctx.input_size = json.size();
    JsonMessageCodec mc(ctx);
    const JsonValue& v = DecodeMessageRoot(ctx, doc, 2);
    PathGuard g(ctx.path, "$value");
    return mc.ReadElement(v);
}

RR_INTRUSIVE_PTR<MessageElement> JsonCodec::DecodeMessageElement(std::istream& in)
{
    std::string s;
    ReadAll(in, s);
    return DecodeMessageElement(boost::string_ref(s));
}

} // namespace RobotRaconteur
