/**
 * @file Json.h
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

#pragma once

#include "RobotRaconteur/Message.h"
#include "RobotRaconteur/ServiceDefinition.h"
#include <iosfwd>

namespace RobotRaconteur
{

class ROBOTRACONTEUR_CORE_API RobotRaconteurNode;

namespace detail
{
class JsonCodec_impl;
}

/**
 * @brief Encodes and decodes Robot Raconteur values and messages as JSON
 *
 * Implements the Robot Raconteur JSON Encoding Standard and the JSON Message Profile.
 *
 * Values are exchanged as MessageElement, laid out exactly as the packing functions of
 * Robot Raconteur Core, the generated code, and the language bindings lay them out. A value
 * decoded from JSON can be unpacked with RobotRaconteurNode::UnpackStructure(),
 * RobotRaconteurNode::UnpackVarType(), or a language binding, and a value packed by any of
 * these can be encoded to JSON. The codec uses service definitions instead of generated code
 * to find the types of values. Service definitions are taken from, in order of precedence:
 * the `$robotraconteur-robdef` of the document being decoded, the definitions added with
 * AddServiceDefinition(), and the service types registered with the node, if a node is given.
 *
 * Messages, message entries, and message elements are encoded in the form of the JSON Message
 * Profile. These are self describing and do not need service definitions.
 *
 * `$b64value` is always accepted when decoding. SetUseBase64() selects whether it is written
 * when encoding: for numeric arrays and namedarray arrays of values, and for all numeric
 * `Data` of message elements. SetBase64ArrayLengthThreshold() selects it for long arrays only.
 * Scalars of values are always written in plain form.
 *
 * Compact output (indent -1, the default) never contains a newline character, so each encoded
 * document can be written as one line of a JSON Lines file. To read JSON Lines, read each line
 * with std::getline() and decode it with the string overloads. Stream decoding expects a stream
 * that holds exactly one JSON document.
 *
 * Errors in the JSON text, or values that do not match their type, are reported by throwing
 * InvalidArgumentException. Missing types are reported by throwing ServiceDefinitionException.
 *
 * The JSON parser is strict RFC 8259 JSON: comments, trailing commas, and duplicate property
 * names are errors, and objects and arrays may be nested at most 512 deep.
 *
 * JsonCodec is not thread safe. Use one codec per thread, or synchronize access.
 */
class ROBOTRACONTEUR_CORE_API JsonCodec
{
  public:
    /** @brief Construct a codec without a node. Types are found only in added service definitions */
    JsonCodec();

    /**
     * @brief Construct a codec that also finds types in the service types registered with node
     *
     * @param node The node to search for service types
     */
    explicit JsonCodec(const RR_SHARED_PTR<RobotRaconteurNode>& node);

    ~JsonCodec();

    JsonCodec(const JsonCodec& other);
    JsonCodec& operator=(const JsonCodec& other);

    /**
     * @brief Add a service definition used to find types
     *
     * Definitions with the same name as an existing definition replace it.
     *
     * @param def The verified service definition
     */
    void AddServiceDefinition(const RR_SHARED_PTR<ServiceDefinition>& def);

    /** @brief Add service definitions used to find types */
    void AddServiceDefinitions(const std::vector<RR_SHARED_PTR<ServiceDefinition> >& defs);

    /** @brief Write numeric arrays as `$b64value`. Default false. Base64 is always accepted when decoding */
    void SetUseBase64(bool use_base64);
    /** @brief Get whether numeric arrays are written as `$b64value` */
    bool GetUseBase64() const;

    /**
     * @brief Write arrays longer than a threshold as `$b64value`
     *
     * When SetUseBase64() is false, numeric arrays and namedarray arrays with more elements than
     * this threshold are written as `$b64value`, and shorter ones are written in plain form. This
     * keeps small arrays readable while large arrays stay compact. The length counts array
     * elements, not bytes: for a namedarray it is the number of namedarray elements, and for a
     * multidimarray it is the total number of elements. An array that grows past the threshold
     * changes form, which shows the whole array as changed in a line diff.
     *
     * A negative value (-1) disables the threshold. Default -1. Has no effect when SetUseBase64()
     * is true.
     */
    void SetBase64ArrayLengthThreshold(int32_t threshold);
    /** @brief Get the array length threshold for `$b64value`, or -1 if disabled */
    int32_t GetBase64ArrayLengthThreshold() const;

    /**
     * @brief Set the output formatting
     *
     * A negative value (-1) writes compact output on one line. 0 writes one element per line
     * with no indentation, which gives small line-based diffs for storage in version control.
     * A positive value writes one element per line, indenting each level by that many spaces.
     * When the value is 0 or more, the output ends with a newline.
     * Default -1
     */
    void SetIndent(int32_t indent);
    /** @brief Get the indentation */
    int32_t GetIndent() const;

    /**
     * @brief Write `$robotraconteur-robdef` with the service definitions used by the document. Default false
     *
     * The definitions written are those of the types encoded, and the definitions they import.
     * The property is left out when the document uses no service definitions.
     */
    void SetEmbedServiceDefinitions(bool embed);
    /** @brief Get whether service definitions are embedded in documents */
    bool GetEmbedServiceDefinitions() const;

    /**
     * @brief Encode a value as a JSON document
     *
     * @param el The packed value. The element name is ignored
     * @param type The type of the value as a type string, with named types fully qualified
     * @return std::string The JSON document
     */
    std::string EncodeDocument(const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type);
    /** @brief Encode a value as a JSON document, writing to a stream */
    void EncodeDocument(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type);

    /**
     * @brief Decode a JSON document to a value
     *
     * @param json The JSON document
     * @param type_out The type of the value, from the document root `$type`
     * @param element_name The name of the returned element
     * @return RR_INTRUSIVE_PTR<MessageElement> The packed value
     */
    RR_INTRUSIVE_PTR<MessageElement> DecodeDocument(boost::string_ref json, std::string& type_out,
                                                    boost::string_ref element_name = "value");
    /** @brief Decode a JSON document to a value, reading from a stream */
    RR_INTRUSIVE_PTR<MessageElement> DecodeDocument(std::istream& in, std::string& type_out,
                                                    boost::string_ref element_name = "value");

    /**
     * @brief Encode a value as JSON, without the document root
     *
     * The result is the plain form of the value, or an envelope where one is needed, such as
     * for `$b64value`. Use for values whose type is known to the reader, such as function arguments.
     *
     * @param el The packed value
     * @param type The type of the value
     * @return std::string The JSON value
     */
    std::string EncodeValue(const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type);
    /** @brief Encode a value as JSON without the document root, writing to a stream */
    void EncodeValue(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& el, boost::string_ref type);

    /**
     * @brief Decode a JSON value of a known type, without the document root
     *
     * @param json The value in plain form or as an envelope
     * @param type The type of the value
     * @param element_name The name of the returned element
     * @return RR_INTRUSIVE_PTR<MessageElement> The packed value
     */
    RR_INTRUSIVE_PTR<MessageElement> DecodeValue(boost::string_ref json, boost::string_ref type,
                                                 boost::string_ref element_name = "value");
    /** @brief Decode a JSON value of a known type, reading from a stream */
    RR_INTRUSIVE_PTR<MessageElement> DecodeValue(std::istream& in, boost::string_ref type,
                                                 boost::string_ref element_name = "value");

    /** @brief Encode a message as a JSON document with `$type` `$message` */
    std::string EncodeMessage(const RR_INTRUSIVE_PTR<Message>& m);
    /** @brief Encode a message as a JSON document, writing to a stream */
    void EncodeMessage(std::ostream& out, const RR_INTRUSIVE_PTR<Message>& m);
    /** @brief Encode a message entry as a JSON document with `$type` `$messageentry` */
    std::string EncodeMessageEntry(const RR_INTRUSIVE_PTR<MessageEntry>& m);
    /** @brief Encode a message entry as a JSON document, writing to a stream */
    void EncodeMessageEntry(std::ostream& out, const RR_INTRUSIVE_PTR<MessageEntry>& m);
    /** @brief Encode a message element as a JSON document with `$type` `$messageelement` */
    std::string EncodeMessageElement(const RR_INTRUSIVE_PTR<MessageElement>& m);
    /** @brief Encode a message element as a JSON document, writing to a stream */
    void EncodeMessageElement(std::ostream& out, const RR_INTRUSIVE_PTR<MessageElement>& m);

    /** @brief Decode a JSON document with `$type` `$message` */
    RR_INTRUSIVE_PTR<Message> DecodeMessage(boost::string_ref json);
    /** @brief Decode a JSON document with `$type` `$message`, reading from a stream */
    RR_INTRUSIVE_PTR<Message> DecodeMessage(std::istream& in);
    /** @brief Decode a JSON document with `$type` `$messageentry` */
    RR_INTRUSIVE_PTR<MessageEntry> DecodeMessageEntry(boost::string_ref json);
    /** @brief Decode a JSON document with `$type` `$messageentry`, reading from a stream */
    RR_INTRUSIVE_PTR<MessageEntry> DecodeMessageEntry(std::istream& in);
    /** @brief Decode a JSON document with `$type` `$messageelement` */
    RR_INTRUSIVE_PTR<MessageElement> DecodeMessageElement(boost::string_ref json);
    /** @brief Decode a JSON document with `$type` `$messageelement`, reading from a stream */
    RR_INTRUSIVE_PTR<MessageElement> DecodeMessageElement(std::istream& in);

  private:
    RR_SHARED_PTR<detail::JsonCodec_impl> impl;
};

} // namespace RobotRaconteur
