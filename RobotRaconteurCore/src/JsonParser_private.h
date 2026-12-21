/**
 * @file JsonParser_private.h
 *
 * @author John Wason, PhD
 *
 * @copyright Copyright 2011-2026 Wason Technology, LLC
 *
 * @par License
 * Software License Agreement (Apache License)
 * @par
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * @par
 * http://www.apache.org/licenses/LICENSE-2.0
 * @par
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Minimal strict JSON (RFC 8259) parser and writer used by JsonCodec.
// Private to RobotRaconteurCore. Written in C++98 and depends only on the
// standard library, so that it does not affect the ABI of the library.

#pragma once

#include <cstddef>
#include <stdint.h>
#include <deque>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace RobotRaconteur
{
namespace detail
{
namespace json
{

/** Maximum nesting of objects and arrays, counting the root as 1 */
const size_t JsonMaxDepth = 512;

class JsonError : public std::runtime_error
{
  public:
    explicit JsonError(const std::string& msg) : std::runtime_error(msg) {}
};

enum JsonKind
{
    JsonKind_null = 0,
    JsonKind_bool,
    JsonKind_number,
    JsonKind_string,
    JsonKind_array,
    JsonKind_object
};

class JsonValue
{
  public:
    JsonKind kind;
    bool boolean;
    // Raw number text for numbers (exact, as written), decoded UTF-8 for strings
    std::string text;
    std::vector<const JsonValue*> items;
    std::vector<std::pair<std::string, const JsonValue*> > members;
    // Byte offset in the input, for error messages
    size_t offset;

    JsonValue() : kind(JsonKind_null), boolean(false), offset(0) {}

    bool is_null() const { return kind == JsonKind_null; }
    bool is_bool() const { return kind == JsonKind_bool; }
    bool is_number() const { return kind == JsonKind_number; }
    bool is_string() const { return kind == JsonKind_string; }
    bool is_array() const { return kind == JsonKind_array; }
    bool is_object() const { return kind == JsonKind_object; }

    /** Find a member of an object, or NULL */
    const JsonValue* find(const char* name) const;
    const JsonValue* find(const std::string& name) const;
};

/** Name of a kind, for error messages */
const char* JsonKindName(JsonKind k);

/**
 * A parsed JSON document. Owns all values. Values are stable in memory for the
 * lifetime of the document.
 */
class JsonDocument
{
  public:
    JsonDocument();

    /** Parse a complete JSON text. Throws JsonError. */
    void parse(const char* data, size_t len);

    const JsonValue& root() const;

  private:
    JsonDocument(const JsonDocument&);
    JsonDocument& operator=(const JsonDocument&);

    std::deque<JsonValue> values;
    const JsonValue* root_;

    friend class JsonParser;
};

/**
 * Streaming JSON writer. Validates that strings are UTF-8 and that nesting
 * does not exceed JsonMaxDepth. A negative indent writes compact output with no newlines.
 * Indent 0 writes one element per line with no indentation. When indent is 0 or more, the
 * document ends with a newline.
 */
class JsonWriter
{
  public:
    JsonWriter(std::ostream& out, int indent);

    void begin_object();
    void end_object();
    void begin_array();
    void end_array();
    void key(const std::string& k);
    void value_null();
    void value_bool(bool b);
    /** Write a number already formatted as valid JSON number text */
    void value_number_text(const std::string& n);
    void value_string(const std::string& s);
    void value_string(const char* s, size_t len);

    size_t depth() const { return stack.size(); }

  private:
    void before_value();
    void after_value();
    void newline_indent(size_t level);

    std::ostream& out;
    int indent;
    struct Level
    {
        bool is_object;
        size_t count;
        bool expect_value;
        Level() : is_object(false), count(0), expect_value(false) {}
    };
    std::vector<Level> stack;
    bool root_written;
};

/** Write a JSON string literal, with quotes and escapes. Throws JsonError for invalid UTF-8. */
void WriteJsonString(std::ostream& out, const char* s, size_t len);

/** Validate UTF-8. Rejects overlong forms, surrogates, and code points above U+10FFFF. */
bool IsValidUtf8(const char* s, size_t len);

// Base64, RFC 4648 with padding
std::string Base64Encode(const unsigned char* data, size_t len);
/** Strict decode: requires padding, rejects whitespace and invalid characters. Throws JsonError. */
void Base64Decode(const std::string& s, std::vector<unsigned char>& out);

// Number formatting and parsing, independent of the C locale

/**
 * Shortest decimal that reads back to the same double, written as Python's float repr() writes it:
 * 1.0, 0.0001, 1e-05, 1e+16, -0.0. Finite values only.
 */
std::string FormatDouble(double v);
/**
 * Decimal that reads back to the same float: the shortest decimal for the float, read as a double
 * and written by FormatDouble(), as the Python codec does. Finite values only.
 */
std::string FormatSingle(float v);
/** Parse JSON number text directly to double. Throws JsonError if out of range. */
double ParseDouble(const std::string& text);
/** Parse JSON number text directly to float, without rounding through double. Throws JsonError if out of range. */
float ParseSingle(const std::string& text);

/** True if text is a JSON number without fraction or exponent */
bool IsIntegerText(const std::string& text);
/**
 * Parse decimal integer text (optional leading '-', no leading zeros) to sign and magnitude.
 * Returns false on syntax error or if the magnitude exceeds 2^64-1.
 */
bool ParseIntegerText(const std::string& text, bool& negative, uint64_t& magnitude);
std::string FormatUnsigned(uint64_t v);
std::string FormatSigned(int64_t v);

} // namespace json
} // namespace detail
} // namespace RobotRaconteur
