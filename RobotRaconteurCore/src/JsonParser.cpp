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

// Strict RFC 8259 JSON parser and writer. C++98. UTF handling uses the
// header-only Boost.Locale UTF traits.

#include "JsonParser_private.h"

#include <boost/array.hpp>
#include <boost/locale/utf.hpp>
#include <clocale>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdlib.h>
#include <cstring>
#include <iterator>
#include <locale>
#include <ostream>
#include <set>
#include <sstream>

namespace RobotRaconteur
{
namespace detail
{
namespace json
{

// JsonValue

const JsonValue* JsonValue::find(const char* name) const
{
    for (size_t i = 0; i < members.size(); i++)
    {
        if (members[i].first == name)
            return members[i].second;
    }
    return NULL;
}

const JsonValue* JsonValue::find(const std::string& name) const { return find(name.c_str()); }

const char* JsonKindName(JsonKind k)
{
    switch (k)
    {
    case JsonKind_null:
        return "null";
    case JsonKind_bool:
        return "boolean";
    case JsonKind_number:
        return "number";
    case JsonKind_string:
        return "string";
    case JsonKind_array:
        return "array";
    case JsonKind_object:
        return "object";
    default:
        return "unknown";
    }
}

// UTF-8

namespace
{
typedef boost::locale::utf::utf_traits<char> utf8_traits;
typedef boost::locale::utf::utf_traits<uint16_t> utf16_traits;

// Returns the length of the valid UTF-8 sequence at s, or 0 if invalid.
// Boost.Locale rejects overlong forms, surrogates and code points above U+10FFFF.
size_t Utf8SequenceLength(const char* s, const char* end)
{
    const char* p = s;
    boost::locale::utf::code_point cp = utf8_traits::decode(p, end);
    if (cp == boost::locale::utf::illegal || cp == boost::locale::utf::incomplete)
        return 0;
    return static_cast<size_t>(p - s);
}

void AppendUtf8(std::string& out, boost::locale::utf::code_point cp)
{
    utf8_traits::encode(cp, std::back_inserter(out));
}
} // namespace

bool IsValidUtf8(const char* s, size_t len)
{
    const char* p = s;
    const char* end = s + len;
    while (p < end)
    {
        size_t n = Utf8SequenceLength(p, end);
        if (n == 0)
            return false;
        p += n;
    }
    return true;
}

// Parser

class JsonParser
{
  public:
    JsonParser(JsonDocument& doc, const char* data, size_t len) : doc(doc), p(data), begin(data), end(data + len) {}

    const JsonValue* parse_document()
    {
        skip_ws();
        const JsonValue* v = parse_value(1);
        skip_ws();
        if (p != end)
            fail("Unexpected data after JSON value");
        return v;
    }

  private:
    JsonDocument& doc;
    const char* p;
    const char* begin;
    const char* end;

    void fail(const std::string& msg) const
    {
        // Compute line and column for the message
        size_t line = 1;
        size_t col = 1;
        for (const char* c = begin; c < p && c < end; ++c)
        {
            if (*c == '\n')
            {
                line++;
                col = 1;
            }
            else
            {
                col++;
            }
        }
        std::ostringstream ss;
        ss.imbue(std::locale::classic());
        ss << "JSON parse error at line " << line << " column " << col << ": " << msg;
        throw JsonError(ss.str());
    }

    void skip_ws()
    {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
            ++p;
    }

    JsonValue* new_value(JsonKind k)
    {
        doc.values.push_back(JsonValue());
        JsonValue* v = &doc.values.back();
        v->kind = k;
        v->offset = static_cast<size_t>(p - begin);
        return v;
    }

    bool match_literal(const char* lit)
    {
        size_t n = std::strlen(lit);
        if (static_cast<size_t>(end - p) < n || std::memcmp(p, lit, n) != 0)
            return false;
        p += n;
        return true;
    }

    const JsonValue* parse_value(size_t depth)
    {
        if (p >= end)
            fail("Unexpected end of input");
        char c = *p;
        switch (c)
        {
        case '{':
            return parse_object(depth);
        case '[':
            return parse_array(depth);
        case '"': {
            JsonValue* v = new_value(JsonKind_string);
            parse_string(v->text);
            return v;
        }
        case 't': {
            JsonValue* v = new_value(JsonKind_bool);
            if (!match_literal("true"))
                fail("Invalid literal");
            v->boolean = true;
            return v;
        }
        case 'f': {
            JsonValue* v = new_value(JsonKind_bool);
            if (!match_literal("false"))
                fail("Invalid literal");
            v->boolean = false;
            return v;
        }
        case 'n': {
            JsonValue* v = new_value(JsonKind_null);
            if (!match_literal("null"))
                fail("Invalid literal");
            return v;
        }
        case '/':
            fail("Comments are not allowed in JSON");
            return NULL;
        default:
            if (c == '-' || (c >= '0' && c <= '9'))
                return parse_number();
            fail("Unexpected character");
            return NULL;
        }
    }

    const JsonValue* parse_number()
    {
        JsonValue* v = new_value(JsonKind_number);
        const char* start = p;
        if (p < end && *p == '-')
            ++p;
        if (p >= end)
            fail("Invalid number");
        if (*p == '0')
        {
            ++p;
            if (p < end && *p >= '0' && *p <= '9')
                fail("Leading zeros are not allowed in numbers");
        }
        else if (*p >= '1' && *p <= '9')
        {
            while (p < end && *p >= '0' && *p <= '9')
                ++p;
        }
        else
        {
            fail("Invalid number");
        }
        if (p < end && *p == '.')
        {
            ++p;
            if (p >= end || !(*p >= '0' && *p <= '9'))
                fail("Invalid number fraction");
            while (p < end && *p >= '0' && *p <= '9')
                ++p;
        }
        if (p < end && (*p == 'e' || *p == 'E'))
        {
            ++p;
            if (p < end && (*p == '+' || *p == '-'))
                ++p;
            if (p >= end || !(*p >= '0' && *p <= '9'))
                fail("Invalid number exponent");
            while (p < end && *p >= '0' && *p <= '9')
                ++p;
        }
        v->text.assign(start, p);
        return v;
    }

    uint32_t parse_hex4()
    {
        if (end - p < 4)
            fail("Invalid unicode escape");
        uint32_t v = 0;
        for (int i = 0; i < 4; i++)
        {
            char c = *p++;
            v <<= 4;
            if (c >= '0' && c <= '9')
                v |= static_cast<uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f')
                v |= static_cast<uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                v |= static_cast<uint32_t>(c - 'A' + 10);
            else
            {
                --p;
                fail("Invalid unicode escape");
            }
        }
        return v;
    }

    void parse_string(std::string& out)
    {
        // Assumes *p == '"'
        ++p;
        out.clear();
        while (true)
        {
            if (p >= end)
                fail("Unterminated string");
            unsigned char c = static_cast<unsigned char>(*p);
            if (c == '"')
            {
                ++p;
                return;
            }
            if (c < 0x20)
                fail("Control characters must be escaped in strings");
            if (c == '\\')
            {
                ++p;
                if (p >= end)
                    fail("Unterminated string");
                char e = *p++;
                switch (e)
                {
                case '"':
                    out += '"';
                    break;
                case '\\':
                    out += '\\';
                    break;
                case '/':
                    out += '/';
                    break;
                case 'b':
                    out += '\b';
                    break;
                case 'f':
                    out += '\f';
                    break;
                case 'n':
                    out += '\n';
                    break;
                case 'r':
                    out += '\r';
                    break;
                case 't':
                    out += '\t';
                    break;
                case 'u': {
                    // Combine UTF-16 escapes with Boost.Locale; unpaired surrogates are illegal
                    boost::array<uint16_t, 2> units = {};
                    size_t nunits = 1;
                    units[0] = static_cast<uint16_t>(parse_hex4());
                    if (units[0] >= 0xD800 && units[0] <= 0xDBFF)
                    {
                        if (end - p < 6 || p[0] != '\\' || p[1] != 'u')
                            fail("Unpaired surrogate in string");
                        p += 2;
                        units[1] = static_cast<uint16_t>(parse_hex4());
                        nunits = 2;
                    }
                    const uint16_t* up = units.data();
                    const uint16_t* units_end = units.data() + nunits;
                    boost::locale::utf::code_point cp = utf16_traits::decode(up, units_end);
                    if (cp == boost::locale::utf::illegal || cp == boost::locale::utf::incomplete || up != units_end)
                        fail("Unpaired surrogate in string");
                    AppendUtf8(out, cp);
                    break;
                }
                default:
                    --p;
                    fail("Invalid escape in string");
                }
                continue;
            }
            if (c < 0x80)
            {
                out += static_cast<char>(c);
                ++p;
                continue;
            }
            size_t n = Utf8SequenceLength(p, end);
            if (n == 0)
                fail("Invalid UTF-8 in string");
            out.append(p, n);
            p += n;
        }
    }

    const JsonValue* parse_array(size_t depth)
    {
        if (depth > JsonMaxDepth)
            fail("JSON nesting exceeds maximum depth of 512");
        JsonValue* v = new_value(JsonKind_array);
        ++p;
        skip_ws();
        if (p < end && *p == ']')
        {
            ++p;
            return v;
        }
        while (true)
        {
            skip_ws();
            v->items.push_back(parse_value(depth + 1));
            skip_ws();
            if (p >= end)
                fail("Unterminated array");
            if (*p == ',')
            {
                ++p;
                skip_ws();
                if (p < end && *p == ']')
                    fail("Trailing commas are not allowed");
                continue;
            }
            if (*p == ']')
            {
                ++p;
                return v;
            }
            fail("Expected ',' or ']' in array");
        }
    }

    const JsonValue* parse_object(size_t depth)
    {
        if (depth > JsonMaxDepth)
            fail("JSON nesting exceeds maximum depth of 512");
        JsonValue* v = new_value(JsonKind_object);
        ++p;
        skip_ws();
        if (p < end && *p == '}')
        {
            ++p;
            return v;
        }
        std::set<std::string> names;
        while (true)
        {
            skip_ws();
            if (p >= end || *p != '"')
            {
                if (p < end && *p == '}')
                    fail("Trailing commas are not allowed");
                fail("Expected property name string");
            }
            const char* name_pos = p;
            std::string name;
            parse_string(name);
            if (!names.insert(name).second)
            {
                p = name_pos;
                fail("Duplicate property name \"" + name + "\"");
            }
            skip_ws();
            if (p >= end || *p != ':')
                fail("Expected ':' after property name");
            ++p;
            skip_ws();
            const JsonValue* member = parse_value(depth + 1);
            v->members.push_back(std::make_pair(name, member));
            skip_ws();
            if (p >= end)
                fail("Unterminated object");
            if (*p == ',')
            {
                ++p;
                continue;
            }
            if (*p == '}')
            {
                ++p;
                return v;
            }
            fail("Expected ',' or '}' in object");
        }
    }
};

JsonDocument::JsonDocument() : root_(NULL) {}

void JsonDocument::parse(const char* data, size_t len)
{
    values.clear();
    root_ = NULL;
    JsonParser parser(*this, data, len);
    root_ = parser.parse_document();
}

const JsonValue& JsonDocument::root() const
{
    if (!root_)
        throw JsonError("JSON document is empty");
    return *root_;
}

// Writer

void WriteJsonString(std::ostream& out, const char* s, size_t len)
{
    static const char hex[] = "0123456789abcdef"; // NOLINT(cppcoreguidelines-avoid-c-arrays)
    if (!IsValidUtf8(s, len))
        throw JsonError("String is not valid UTF-8");
    out.put('"');
    size_t run_start = 0;
    for (size_t i = 0; i < len; i++)
    {
        unsigned char c = static_cast<unsigned char>(s[i]);
        const char* esc = NULL;
        boost::array<char, 7> ubuf = {};
        switch (c)
        {
        case '"':
            esc = "\\\"";
            break;
        case '\\':
            esc = "\\\\";
            break;
        case '\b':
            esc = "\\b";
            break;
        case '\f':
            esc = "\\f";
            break;
        case '\n':
            esc = "\\n";
            break;
        case '\r':
            esc = "\\r";
            break;
        case '\t':
            esc = "\\t";
            break;
        default:
            if (c < 0x20)
            {
                ubuf[0] = '\\';
                ubuf[1] = 'u';
                ubuf[2] = '0';
                ubuf[3] = '0';
                ubuf[4] = hex[c >> 4];
                ubuf[5] = hex[c & 0xF];
                ubuf[6] = 0;
                esc = ubuf.data();
            }
        }
        if (esc)
        {
            if (i > run_start)
                out.write(s + run_start, static_cast<std::streamsize>(i - run_start));
            out << esc;
            run_start = i + 1;
        }
    }
    if (len > run_start)
        out.write(s + run_start, static_cast<std::streamsize>(len - run_start));
    out.put('"');
}

JsonWriter::JsonWriter(std::ostream& out, int indent) : out(out), indent(indent < 0 ? -1 : indent), root_written(false)
{}

void JsonWriter::newline_indent(size_t level)
{
    if (indent < 0)
        return;
    out.put('\n');
    for (size_t i = 0; i < level * static_cast<size_t>(indent); i++)
        out.put(' ');
}

void JsonWriter::after_value()
{
    // End a multi-line document with a newline, as text files in version control expect
    if (stack.empty() && indent >= 0)
        out.put('\n');
}

void JsonWriter::before_value()
{
    if (stack.empty())
    {
        if (root_written)
            throw JsonError("JSON writer: only one root value allowed");
        root_written = true;
        return;
    }
    Level& l = stack.back();
    if (l.is_object)
    {
        if (!l.expect_value)
            throw JsonError("JSON writer: expected key");
        l.expect_value = false;
        return;
    }
    if (l.count > 0)
        out.put(',');
    newline_indent(stack.size());
    l.count++;
}

void JsonWriter::begin_object()
{
    before_value();
    if (stack.size() + 1 > JsonMaxDepth)
        throw JsonError("JSON nesting exceeds maximum depth of 512");
    out.put('{');
    Level l;
    l.is_object = true;
    l.count = 0;
    l.expect_value = false;
    stack.push_back(l);
}

void JsonWriter::end_object()
{
    if (stack.empty() || !stack.back().is_object || stack.back().expect_value)
        throw JsonError("JSON writer: invalid end_object");
    size_t count = stack.back().count;
    stack.pop_back();
    if (count > 0)
        newline_indent(stack.size());
    out.put('}');
    after_value();
}

void JsonWriter::begin_array()
{
    before_value();
    if (stack.size() + 1 > JsonMaxDepth)
        throw JsonError("JSON nesting exceeds maximum depth of 512");
    out.put('[');
    Level l;
    l.is_object = false;
    l.count = 0;
    l.expect_value = false;
    stack.push_back(l);
}

void JsonWriter::end_array()
{
    if (stack.empty() || stack.back().is_object)
        throw JsonError("JSON writer: invalid end_array");
    size_t count = stack.back().count;
    stack.pop_back();
    if (count > 0)
        newline_indent(stack.size());
    out.put(']');
    after_value();
}

void JsonWriter::key(const std::string& k)
{
    if (stack.empty() || !stack.back().is_object || stack.back().expect_value)
        throw JsonError("JSON writer: unexpected key");
    Level& l = stack.back();
    if (l.count > 0)
        out.put(',');
    newline_indent(stack.size());
    l.count++;
    WriteJsonString(out, k.c_str(), k.size());
    out.put(':');
    if (indent >= 0)
        out.put(' ');
    l.expect_value = true;
}

void JsonWriter::value_null()
{
    before_value();
    out << "null";
    after_value();
}

void JsonWriter::value_bool(bool b)
{
    before_value();
    out << (b ? "true" : "false");
    after_value();
}

void JsonWriter::value_number_text(const std::string& n)
{
    before_value();
    out << n;
    after_value();
}

void JsonWriter::value_string(const std::string& s) { value_string(s.c_str(), s.size()); }

void JsonWriter::value_string(const char* s, size_t len)
{
    before_value();
    WriteJsonString(out, s, len);
    after_value();
}

// Base64

namespace
{
// NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays)
const char b64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int b64_value(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 26;
    if (c >= '0' && c <= '9')
        return c - '0' + 52;
    if (c == '+')
        return 62;
    if (c == '/')
        return 63;
    return -1;
}
} // namespace

std::string Base64Encode(const unsigned char* data, size_t len)
{
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    size_t i = 0;
    while (i + 3 <= len)
    {
        uint32_t v = (static_cast<uint32_t>(data[i]) << 16) | (static_cast<uint32_t>(data[i + 1]) << 8) | data[i + 2];
        out += b64_chars[(v >> 18) & 0x3F];
        out += b64_chars[(v >> 12) & 0x3F];
        out += b64_chars[(v >> 6) & 0x3F];
        out += b64_chars[v & 0x3F];
        i += 3;
    }
    size_t rem = len - i;
    if (rem == 1)
    {
        uint32_t v = static_cast<uint32_t>(data[i]) << 16;
        out += b64_chars[(v >> 18) & 0x3F];
        out += b64_chars[(v >> 12) & 0x3F];
        out += "==";
    }
    else if (rem == 2)
    {
        uint32_t v = (static_cast<uint32_t>(data[i]) << 16) | (static_cast<uint32_t>(data[i + 1]) << 8);
        out += b64_chars[(v >> 18) & 0x3F];
        out += b64_chars[(v >> 12) & 0x3F];
        out += b64_chars[(v >> 6) & 0x3F];
        out += '=';
    }
    return out;
}

void Base64Decode(const std::string& s, std::vector<unsigned char>& out)
{
    out.clear();
    if (s.size() % 4 != 0)
        throw JsonError("Invalid base64: length must be a multiple of 4");
    out.reserve((s.size() / 4) * 3);
    for (size_t i = 0; i < s.size(); i += 4)
    {
        bool last = (i + 4 == s.size());
        boost::array<int, 4> v = {};
        int pad = 0;
        for (int j = 0; j < 4; j++)
        {
            char c = s[i + j];
            if (c == '=')
            {
                if (!last || j < 2)
                    throw JsonError("Invalid base64 padding");
                v[j] = 0;
                pad++;
            }
            else
            {
                if (pad > 0)
                    throw JsonError("Invalid base64 padding");
                v[j] = b64_value(c);
                if (v[j] < 0)
                    throw JsonError("Invalid base64 character");
            }
        }
        uint32_t w = (static_cast<uint32_t>(v[0]) << 18) | (static_cast<uint32_t>(v[1]) << 12) |
                     (static_cast<uint32_t>(v[2]) << 6) | static_cast<uint32_t>(v[3]);
        // Reject non-canonical encodings where padding bits are not zero
        if (pad == 1 && (v[2] & 0x3) != 0)
            throw JsonError("Invalid base64: nonzero padding bits");
        if (pad == 2 && (v[1] & 0xF) != 0)
            throw JsonError("Invalid base64: nonzero padding bits");
        out.push_back(static_cast<unsigned char>((w >> 16) & 0xFF));
        if (pad < 2)
            out.push_back(static_cast<unsigned char>((w >> 8) & 0xFF));
        if (pad < 1)
            out.push_back(static_cast<unsigned char>(w & 0xFF));
    }
}

// Numbers

namespace
{
// C library conversion for the fallback in ParseFloatText
template <typename T>
T StrToFloat(const char* s, char** end);

template <>
double StrToFloat<double>(const char* s, char** end)
{
    return std::strtod(s, end);
}

template <>
float StrToFloat<float>(const char* s, char** end)
{
#if defined(_MSC_VER) && _MSC_VER < 1800
    // No strtof before Visual Studio 2013. Only reached when the stream conversion failed
    return static_cast<float>(std::strtod(s, end));
#else
    return ::strtof(s, end);
#endif
}

// Convert with strtod/strtof. These follow the C locale's decimal point, so substitute it for '.'.
// Underflow (a subnormal or zero result) reports ERANGE but is a valid conversion; overflow is rejected.
template <typename T>
bool ParseFloatTextC(const std::string& text, T& out)
{
    std::string s;
    const char* dp = std::localeconv()->decimal_point;
    std::string point = (dp && *dp) ? dp : ".";
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == '.')
            s += point;
        else
            s += text[i];
    }
    char* end = NULL;
    T v = StrToFloat<T>(s.c_str(), &end);
    if (end != s.c_str() + s.size())
        return false;
    if (v > std::numeric_limits<T>::max() || v < -std::numeric_limits<T>::max())
        return false;
    out = v;
    return true;
}

template <typename T>
bool ParseFloatText(const std::string& text, T& out)
{
    std::istringstream is(text);
    is.imbue(std::locale::classic());
    T v = 0;
    is >> v;
    // Must consume all input
    if (!is.fail() && is.peek() == std::char_traits<char>::eof())
    {
        out = v;
        return true;
    }
    // libc++ fails the stream whenever strtod reports ERANGE, including for subnormal results such as 5e-324.
    // Use the C library directly so subnormals convert the same way on every platform.
    return ParseFloatTextC(text, out);
}

// Render scientific text "d.ddde+XX" in the style of Python's float repr(), which Python's json
// module writes, so that both codecs give the same text: plain decimal with at least one digit
// after the point for exponents from -4 to 15, such as 1.0 and 0.0001, otherwise exponent form
// with at least two exponent digits, such as 1e+16 and 1.5e-05
std::string RenderShortest(const std::string& sci)
{
    std::string mant;
    size_t epos = sci.find('e');
    if (epos == std::string::npos)
        return sci;
    bool neg = false;
    size_t i = 0;
    if (sci[0] == '-')
    {
        neg = true;
        i = 1;
    }
    for (; i < epos; i++)
    {
        if (sci[i] != '.')
            mant += sci[i];
    }
    // Strip trailing zeros of the mantissa digits
    while (mant.size() > 1 && mant[mant.size() - 1] == '0')
        mant.erase(mant.size() - 1);
    int exp = 0;
    {
        std::istringstream es(sci.substr(epos + 1));
        es.imbue(std::locale::classic());
        es >> exp;
    }
    std::string out = neg ? "-" : "";
    int ndigits = static_cast<int>(mant.size());
    if (exp >= 0 && exp < 16)
    {
        if (ndigits <= exp + 1)
        {
            out += mant;
            out.append(static_cast<size_t>(exp) + 1 - static_cast<size_t>(ndigits), '0');
            out += ".0";
        }
        else
        {
            out += mant.substr(0, static_cast<size_t>(exp) + 1);
            out += '.';
            out += mant.substr(static_cast<size_t>(exp) + 1);
        }
        return out;
    }
    if (exp < 0 && exp >= -4)
    {
        out += "0.";
        out.append(static_cast<size_t>(-exp - 1), '0');
        out += mant;
        return out;
    }
    out += mant.substr(0, 1);
    if (ndigits > 1)
    {
        out += '.';
        out += mant.substr(1);
    }
    out += 'e';
    out += (exp < 0) ? '-' : '+';
    std::ostringstream es;
    es.imbue(std::locale::classic());
    es << (exp < 0 ? -exp : exp);
    if (es.str().size() < 2)
        out += '0';
    out += es.str();
    return out;
}

template <typename T>
std::string FormatScientific(T v, int digits)
{
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os.setf(std::ios_base::scientific, std::ios_base::floatfield);
    os.precision(digits - 1);
    os << v;
    return os.str();
}

template <typename T>
std::string FormatShortest(T v, int max_precision)
{
    if (v == 0)
    {
        // Distinguish negative zero: 1/-0 is -inf. VS2010 (WinXP build) has no std::signbit
        if (T(1) / v < 0)
            return "-0.0";
        return "0.0";
    }
    // Round-trip success is monotonic in the number of significant digits, so binary
    // search for the smallest count that reads back to the same value
    int lo = 1;
    int hi = max_precision;
    while (lo < hi)
    {
        int mid = (lo + hi) / 2;
        std::string s = FormatScientific(v, mid);
        T r = 0;
        if (ParseFloatText(s, r) && r == v)
        {
            hi = mid;
        }
        else
        {
            lo = mid + 1;
        }
    }
    return RenderShortest(FormatScientific(v, lo));
}
} // namespace

std::string FormatDouble(double v) { return FormatShortest<double>(v, 17); }

std::string FormatSingle(float v)
{
    // Python writes a single as the repr() of the double nearest its shortest decimal, which is
    // usually the same text but can differ in the last digit. Do the same so the codecs agree.
    double d = 0;
    if (!ParseFloatText(FormatShortest<float>(v, 9), d))
        throw JsonError("Single could not be formatted");
    return FormatDouble(d);
}

double ParseDouble(const std::string& text)
{
    double v = 0;
    if (!ParseFloatText(text, v))
        throw JsonError("Number out of range for double: " + text);
    return v;
}

float ParseSingle(const std::string& text)
{
    float v = 0;
    if (!ParseFloatText(text, v))
        throw JsonError("Number out of range for single: " + text);
    return v;
}

bool IsIntegerText(const std::string& text)
{
    if (text.empty())
        return false;
    for (size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];
        if (c == '.' || c == 'e' || c == 'E')
            return false;
    }
    return true;
}

bool ParseIntegerText(const std::string& text, bool& negative, uint64_t& magnitude)
{
    size_t i = 0;
    negative = false;
    magnitude = 0;
    if (text.empty())
        return false;
    if (text[0] == '-')
    {
        negative = true;
        i = 1;
    }
    if (i >= text.size())
        return false;
    if (text[i] == '0' && text.size() > i + 1)
        return false; // leading zero
    const uint64_t max = ~static_cast<uint64_t>(0);
    for (; i < text.size(); i++)
    {
        char c = text[i];
        if (c < '0' || c > '9')
            return false;
        uint64_t d = static_cast<uint64_t>(c - '0');
        if (magnitude > (max - d) / 10)
            return false;
        magnitude = magnitude * 10 + d;
    }
    return true;
}

std::string FormatUnsigned(uint64_t v)
{
    boost::array<char, 32> buf = {};
    size_t n = 0;
    do
    {
        buf[n++] = static_cast<char>('0' + (v % 10));
        v /= 10;
    } while (v != 0);
    std::string s;
    s.reserve(n);
    while (n > 0)
        s += buf[--n];
    return s;
}

std::string FormatSigned(int64_t v)
{
    if (v < 0)
    {
        // Avoid overflow negating INT64_MIN
        uint64_t m = static_cast<uint64_t>(-(v + 1)) + 1;
        return "-" + FormatUnsigned(m);
    }
    return FormatUnsigned(static_cast<uint64_t>(v));
}

} // namespace json
} // namespace detail
} // namespace RobotRaconteur
