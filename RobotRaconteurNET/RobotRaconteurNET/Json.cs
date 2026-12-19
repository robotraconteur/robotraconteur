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

using System;
using System.Collections.Generic;

namespace RobotRaconteur
{

/**
 * <summary>
 * Encodes and decodes Robot Raconteur values and messages as JSON
 * </summary>
 * <remarks>
 * <para>
 * Implements the Robot Raconteur JSON Encoding Standard and the JSON Message Profile.
 * </para>
 * <para>
 * Values are packed with RobotRaconteurNode.PackAnyType() and unpacked with
 * RobotRaconteurNode.UnpackAnyType(), as generated code packs and unpacks them. T may be a
 * number, an array, a string, a generated structure, pod, namedarray or enum, a MultiDimArray,
 * a List or Dictionary of these, or object for a varvalue. Scalars of numbers are passed as T
 * itself.
 * </para>
 * <para>
 * Types are given as type strings, with named types fully qualified, for example "double[]" or
 * "experimental.my_service.MyStruct{list}". Service definitions are taken from the definitions
 * added with AddServiceDefinition(), the service types registered with the node, and the
 * $robotraconteur-robdef of the document being decoded. A document that embeds a definition with
 * the name of a known one must embed the same definition, or decoding fails. Set
 * UseEmbeddedServiceDefinitions to false to ignore $robotraconteur-robdef for untrusted documents.
 * Values of named types are packed and unpacked with the service types registered with the node.
 * </para>
 * <para>
 * Errors in the JSON text, or values that do not match their type, throw
 * ArgumentException. Missing types throw ServiceDefinitionException.
 * </para>
 * <para>
 * JsonCodec is not thread safe. Use one codec per thread, or synchronize access.
 * </para>
 * </remarks>
 */
public class JsonCodec : IDisposable
{
    WrappedJsonCodec innercodec;
    RobotRaconteurNode node;

    /**
     * <summary>
     * Construct a codec that uses the singleton node RobotRaconteurNode.s
     * </summary>
     */
    public JsonCodec() : this(null)
    {}

    /**
     * <summary>
     * Construct a codec that uses node to find service types, and to pack and unpack values
     * </summary>
     * <param name="node">The node, or null for RobotRaconteurNode.s</param>
     */
    public JsonCodec(RobotRaconteurNode node)
    {
        this.node = node ?? RobotRaconteurNode.s;
        innercodec = new WrappedJsonCodec(this.node);
    }

    /**
     * <summary>
     * The node used to find service types, and to pack and unpack values
     * </summary>
     */
    public RobotRaconteurNode Node
    {
        get {
            return node;
        }
    }

    /**
     * <summary>
     * Add a service definition used to find types
     * </summary>
     * <remarks>
     * Definitions with the same name as an existing definition replace it.
     * </remarks>
     * <param name="def">The verified service definition</param>
     */
    public void AddServiceDefinition(ServiceDefinition def)
    {
        innercodec.AddServiceDefinition(def);
    }

    /**
     * <summary>
     * Add service definitions used to find types
     * </summary>
     * <param name="defs">The verified service definitions</param>
     */
    public void AddServiceDefinitions(IEnumerable<ServiceDefinition> defs)
    {
        foreach (ServiceDefinition d in defs)
        {
            innercodec.AddServiceDefinition(d);
        }
    }

    /**
     * <summary>
     * Write numeric arrays as $b64value. Default false. Base64 is always accepted when decoding
     * </summary>
     */
    public bool UseBase64
    {
        get {
            return innercodec.GetUseBase64();
        }
        set {
            innercodec.SetUseBase64(value);
        }
    }

    /**
     * <summary>
     * Write arrays with more elements than this as $b64value
     * </summary>
     * <remarks>
     * Shorter arrays are written in plain form. The length counts array elements, not bytes. A
     * negative value (-1) disables the threshold. Default -1. Has no effect when UseBase64 is true.
     * </remarks>
     */
    public int Base64ArrayLengthThreshold
    {
        get {
            return innercodec.GetBase64ArrayLengthThreshold();
        }
        set {
            innercodec.SetBase64ArrayLengthThreshold(value);
        }
    }

    /**
     * <summary>
     * The output formatting
     * </summary>
     * <remarks>
     * A negative value (-1) writes compact output on one line. 0 writes one element per line with
     * no indentation. A positive value writes one element per line, indenting each level by that
     * many spaces. Default -1
     * </remarks>
     */
    public int Indent
    {
        get {
            return innercodec.GetIndent();
        }
        set {
            innercodec.SetIndent(value);
        }
    }

    /**
     * <summary>
     * Write $robotraconteur-robdef with the service definitions used by the document. Default false
     * </summary>
     */
    public bool EmbedServiceDefinitions
    {
        get {
            return innercodec.GetEmbedServiceDefinitions();
        }
        set {
            innercodec.SetEmbedServiceDefinitions(value);
        }
    }

    /**
     * <summary>
     * Use the $robotraconteur-robdef of decoded documents for types the codec does not have. Default true
     * </summary>
     * <remarks>
     * When false, $robotraconteur-robdef is ignored. Set it to false for documents that are not
     * trusted to supply types.
     * </remarks>
     */
    public bool UseEmbeddedServiceDefinitions
    {
        get {
            return innercodec.GetUseEmbeddedServiceDefinitions();
        }
        set {
            innercodec.SetUseEmbeddedServiceDefinitions(value);
        }
    }

    /**
     * <summary>
     * Encode a value as JSON, without the document root
     * </summary>
     * <remarks>
     * Use for values whose type is known to the reader, such as function arguments.
     * </remarks>
     * <param name="value">The value</param>
     * <param name="type">The type of the value as a type string, with named types fully qualified</param>
     * <returns>The JSON value</returns>
     */
    public string EncodeValue<T>(T value, string type)
    {
        using (MessageElement el = node.PackAnyType<T>("value", ref value))
        {
            return innercodec.EncodeValue(el, type);
        }
    }

    /**
     * <summary>
     * Decode a JSON value of a known type, without the document root
     * </summary>
     * <param name="json">The value in plain form or as an envelope</param>
     * <param name="type">The type of the value as a type string, with named types fully qualified</param>
     * <returns>The value</returns>
     */
    public T DecodeValue<T>(string json, string type)
    {
        return node.UnpackAnyTypeDispose<T>(innercodec.DecodeValue(json, type));
    }

    /**
     * <summary>
     * Encode a value as a JSON document
     * </summary>
     * <param name="value">The value</param>
     * <param name="type">The type of the value as a type string, with named types fully qualified</param>
     * <returns>The JSON document</returns>
     */
    public string EncodeDocument<T>(T value, string type)
    {
        using (MessageElement el = node.PackAnyType<T>("value", ref value))
        {
            return innercodec.EncodeDocument(el, type);
        }
    }

    /**
     * <summary>
     * Decode a JSON document to a value and its type
     * </summary>
     * <remarks>
     * T must be the type of the value stated by the document, or object to unpack it as a varvalue.
     * </remarks>
     * <param name="json">The JSON document</param>
     * <param name="type">The type of the value, from the document root $type</param>
     * <returns>The value</returns>
     */
    public T DecodeDocument<T>(string json, out string type)
    {
        using (WrappedJsonDecodedDocument doc = innercodec.DecodeDocument(json))
        {
            type = doc.type;
            return node.UnpackAnyTypeDispose<T>(doc.value);
        }
    }

    /**
     * <summary>
     * Encode a message as a JSON document with $type $message
     * </summary>
     */
    public string EncodeMessage(Message m)
    {
        return innercodec.EncodeMessage(m);
    }

    /**
     * <summary>
     * Encode a message entry as a JSON document with $type $messageentry
     * </summary>
     */
    public string EncodeMessageEntry(MessageEntry m)
    {
        return innercodec.EncodeMessageEntry(m);
    }

    /**
     * <summary>
     * Encode a message element as a JSON document with $type $messageelement
     * </summary>
     */
    public string EncodeMessageElement(MessageElement m)
    {
        return innercodec.EncodeMessageElement(m);
    }

    /**
     * <summary>
     * Decode a JSON document with $type $message
     * </summary>
     */
    public Message DecodeMessage(string json)
    {
        return innercodec.DecodeMessage(json);
    }

    /**
     * <summary>
     * Decode a JSON document with $type $messageentry
     * </summary>
     */
    public MessageEntry DecodeMessageEntry(string json)
    {
        return innercodec.DecodeMessageEntry(json);
    }

    /**
     * <summary>
     * Decode a JSON document with $type $messageelement
     * </summary>
     */
    public MessageElement DecodeMessageElement(string json)
    {
        return innercodec.DecodeMessageElement(json);
    }

    /**
     * <summary>
     * Release the native codec
     * </summary>
     */
    public void Dispose()
    {
        innercodec.Dispose();
    }
}

}
