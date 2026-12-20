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
#include "RobotRaconteur/DataTypesPacking.h"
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
 * these can be encoded to JSON. The template overloads that take or return RR_INTRUSIVE_PTR<T> pack and
 * unpack with the node as generated code does, so that unpacked values, such as generated
 * structures, can be used directly. The codec uses service definitions instead of generated code
 * to find the types of values. Service definitions are taken from the definitions added with
 * AddServiceDefinition(), the service types registered with the node, if a node is given, and the
 * `$robotraconteur-robdef` of the document being decoded. A document may only embed a definition the
 * codec already has if it is the same definition: decoding a document that embeds a different
 * definition with the same name fails. SetUseEmbeddedServiceDefinitions(false) ignores
 * `$robotraconteur-robdef`, for documents that are not trusted to supply types.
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
     * @brief Use the `$robotraconteur-robdef` of decoded documents. Default true
     *
     * When true, a document may supply the definitions of types the codec does not have. A
     * definition that has the name of one added with AddServiceDefinition() or registered with the
     * node must be the same definition, or decoding fails. When false, `$robotraconteur-robdef` is
     * ignored and only the definitions of the codec and the node are used.
     */
    void SetUseEmbeddedServiceDefinitions(bool use);
    /** @brief Get whether the service definitions embedded in decoded documents are used */
    bool GetUseEmbeddedServiceDefinitions() const;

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

    /**
     * @brief Encode an unpacked value as a JSON document
     *
     * The value is packed with RobotRaconteurNode::PackAnyType(), as generated code packs it,
     * and encoded as type. T may be RRValue, a generated structure, or a container such as
     * RRList<RRArray<double> >. Structures, pods, and namedarrays need their service type
     * registered with the node: the node given to the constructor, or the singleton node
     * RobotRaconteurNode::s() if none was given. Scalars of numbers are passed as arrays of
     * length 1, scalars of pods and namedarrays as RRPodArray and RRNamedArray of length 1, and
     * strings as RRArray<char>. A null value is encoded as null.
     *
     * @param value The value
     * @param type The type of the value as a type string, with named types fully qualified
     * @return std::string The JSON document
     */
    template <typename T>
    std::string EncodeDocument(const RR_INTRUSIVE_PTR<T>& value, boost::string_ref type)
    {
        return EncodeDocument(PackValue(value), type);
    }
    /** @brief Encode an unpacked value as a JSON document, writing to a stream */
    template <typename T>
    void EncodeDocument(std::ostream& out, const RR_INTRUSIVE_PTR<T>& value, boost::string_ref type)
    {
        EncodeDocument(out, PackValue(value), type);
    }

    /**
     * @brief Encode an unpacked value as JSON, without the document root
     *
     * The value is packed as described for EncodeDocument(const RR_INTRUSIVE_PTR<T>&, boost::string_ref).
     *
     * @param value The value
     * @param type The type of the value
     * @return std::string The JSON value
     */
    template <typename T>
    std::string EncodeValue(const RR_INTRUSIVE_PTR<T>& value, boost::string_ref type)
    {
        return EncodeValue(PackValue(value), type);
    }
    /** @brief Encode an unpacked value as JSON without the document root, writing to a stream */
    template <typename T>
    void EncodeValue(std::ostream& out, const RR_INTRUSIVE_PTR<T>& value, boost::string_ref type)
    {
        EncodeValue(out, PackValue(value), type);
    }

    /**
     * @brief Decode a JSON document to an unpacked value
     *
     * The value is unpacked with RobotRaconteurNode::UnpackAnyType(), using the node described for
     * EncodeDocument(const RR_INTRUSIVE_PTR<T>&, boost::string_ref). Scalars are returned as arrays
     * of length 1, as they are passed to EncodeDocument(). Use RRValue for T to get the value
     * without a cast to a specific type. A `$robotraconteur-robdef` service definition with the
     * name of a service type registered with that node must be the same definition, or decoding
     * fails.
     *
     * @tparam T The type of the returned value, such as RRArray<double> or a generated structure
     * @param json The JSON document
     * @param type_out The type of the value, from the document root `$type`
     * @return RR_INTRUSIVE_PTR<T> The value, or null for a null value
     */
    template <typename T>
    RR_INTRUSIVE_PTR<T> DecodeDocument(boost::string_ref json, std::string& type_out)
    {
        return UnpackValue<T>(DecodeDocumentToUnpack(json, type_out));
    }
    /** @brief Decode a JSON document to an unpacked value, reading from a stream */
    template <typename T>
    RR_INTRUSIVE_PTR<T> DecodeDocument(std::istream& in, std::string& type_out)
    {
        return UnpackValue<T>(DecodeDocumentToUnpack(in, type_out));
    }

    /**
     * @brief Decode a JSON value of a known type to an unpacked value, without the document root
     *
     * The value is unpacked as described for DecodeDocument<T>().
     *
     * @tparam T The type of the returned value
     * @param json The value in plain form or as an envelope
     * @param type The type of the value
     * @return RR_INTRUSIVE_PTR<T> The value, or null for a null value
     */
    template <typename T>
    RR_INTRUSIVE_PTR<T> DecodeValue(boost::string_ref json, boost::string_ref type)
    {
        return UnpackValue<T>(DecodeValue(json, type, "value"));
    }
    /** @brief Decode a JSON value of a known type to an unpacked value, reading from a stream */
    template <typename T>
    RR_INTRUSIVE_PTR<T> DecodeValue(std::istream& in, boost::string_ref type)
    {
        return UnpackValue<T>(DecodeValue(in, type, "value"));
    }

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
    // The node used to pack and unpack values: the node given to the constructor, or the singleton node
    RR_SHARED_PTR<RobotRaconteurNode> GetPackingNode() const;

    // Decode a document that is unpacked with GetPackingNode(). Its embedded service definitions are also checked
    // against the service types registered with that node, which a codec without a node does not search
    RR_INTRUSIVE_PTR<MessageElement> DecodeDocumentToUnpack(boost::string_ref json, std::string& type_out);
    RR_INTRUSIVE_PTR<MessageElement> DecodeDocumentToUnpack(std::istream& in, std::string& type_out);

    template <typename T>
    RR_INTRUSIVE_PTR<MessageElement> PackValue(const RR_INTRUSIVE_PTR<T>& value)
    {
        RR_SHARED_PTR<RobotRaconteurNode> node = GetPackingNode();
        return CreateMessageElement("value", detail::packing::PackAnyType<RR_INTRUSIVE_PTR<T> >(value, node.get()));
    }

    template <typename T>
    RR_INTRUSIVE_PTR<T> UnpackValue(const RR_INTRUSIVE_PTR<MessageElement>& el)
    {
        RR_SHARED_PTR<RobotRaconteurNode> node = GetPackingNode();
        return detail::packing::UnpackAnyType<RR_INTRUSIVE_PTR<T> >(el, node.get());
    }

    RR_SHARED_PTR<detail::JsonCodec_impl> impl;
};

} // namespace RobotRaconteur
