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

package com.robotraconteur;

/**
 * Encodes and decodes Robot Raconteur values and messages as JSON.
 *
 * <p>Implements the Robot Raconteur JSON Encoding Standard and the JSON Message Profile.</p>
 *
 * <p>Values are packed with {@link RobotRaconteurNode#packVarType(Object)} and unpacked with
 * {@link RobotRaconteurNode#unpackVarType(MessageElement)}. A value may be a number, an array, a
 * String, a generated structure, pod or namedarray, a MultiDimArray, or a List or Map of these. Enums
 * are passed as their int value. Decoded numbers are returned as arrays, as for a varvalue.</p>
 *
 * <p>Types are given as type strings, with named types fully qualified, for example
 * {@code "double[]"} or {@code "experimental.my_service.MyStruct{list}"}. Service definitions are
 * taken from the definitions added with {@link #addServiceDefinition}, the service types registered
 * with the node, and the {@code $robotraconteur-robdef} of the document being decoded. A document
 * that embeds a definition with the name of a known one must embed the same definition, or
 * decoding fails. Use {@link #setUseEmbeddedServiceDefinitions} to ignore
 * {@code $robotraconteur-robdef} for untrusted documents. Values of named types are packed and
 * unpacked with the service types registered with the node.</p>
 *
 * <p>Errors in the JSON text, or values that do not match their type, throw a
 * {@code RobotRaconteurException} with {@code MessageErrorType_InvalidArgument}. Missing types throw
 * {@code ServiceDefinitionException}.</p>
 *
 * <p>JsonCodec is not thread safe. Use one codec per thread, or synchronize access.</p>
 */
public class JsonCodec
{
    private WrappedJsonCodec innercodec;
    private RobotRaconteurNode node;

    /** A value decoded from a JSON document, and its type from the document root {@code $type} */
    public static final class Document<T>
    {
        /** The value */
        public final T value;
        /** The type of the value */
        public final String type;

        Document(T value, String type)
        {
            this.value = value;
            this.type = type;
        }
    }

    /** Constructs a codec that uses the singleton node {@link RobotRaconteurNode#s()}. */
    public JsonCodec()
    {
        this(null);
    }

    /**
     * Constructs a codec that uses node to find service types, and to pack and unpack values.
     *
     * @param node the node, or {@code null} for {@link RobotRaconteurNode#s()}
     */
    public JsonCodec(RobotRaconteurNode node)
    {
        this.node = node != null ? node : RobotRaconteurNode.s();
        innercodec = new WrappedJsonCodec(this.node);
    }

    /**
     * Gets the node used to find service types, and to pack and unpack values.
     *
     * @return the node
     */
    public RobotRaconteurNode getNode()
    {
        return node;
    }

    /**
     * Adds a service definition used to find types. Definitions with the same name as an existing
     * definition replace it.
     *
     * @param def the verified service definition
     */
    public void addServiceDefinition(ServiceDefinition def)
    {
        innercodec.addServiceDefinition(def);
    }

    /**
     * Adds service definitions used to find types.
     *
     * @param defs the verified service definitions
     */
    public void addServiceDefinitions(Iterable<ServiceDefinition> defs)
    {
        for (ServiceDefinition d : defs)
        {
            innercodec.addServiceDefinition(d);
        }
    }

    /**
     * Writes numeric arrays as {@code $b64value}. Default false. Base64 is always accepted when
     * decoding.
     *
     * @param useBase64 true to write numeric arrays as {@code $b64value}
     */
    public void setUseBase64(boolean useBase64)
    {
        innercodec.setUseBase64(useBase64);
    }

    /**
     * Gets whether numeric arrays are written as {@code $b64value}.
     *
     * @return true if numeric arrays are written as {@code $b64value}
     */
    public boolean getUseBase64()
    {
        return innercodec.getUseBase64();
    }

    /**
     * Writes arrays with more elements than threshold as {@code $b64value}, and shorter arrays in
     * plain form. The length counts array elements, not bytes. A negative value (-1) disables the
     * threshold. Default -1. Has no effect when {@link #setUseBase64} is true.
     *
     * @param threshold the array length threshold, or -1
     */
    public void setBase64ArrayLengthThreshold(int threshold)
    {
        innercodec.setBase64ArrayLengthThreshold(threshold);
    }

    /**
     * Gets the array length threshold for {@code $b64value}.
     *
     * @return the threshold, or -1 if disabled
     */
    public int getBase64ArrayLengthThreshold()
    {
        return innercodec.getBase64ArrayLengthThreshold();
    }

    /**
     * Sets the output formatting. A negative value (-1) writes compact output on one line. 0 writes
     * one element per line with no indentation. A positive value writes one element per line,
     * indenting each level by that many spaces. Default -1.
     *
     * @param indent the indentation
     */
    public void setIndent(int indent)
    {
        innercodec.setIndent(indent);
    }

    /**
     * Gets the output formatting.
     *
     * @return the indentation
     */
    public int getIndent()
    {
        return innercodec.getIndent();
    }

    /**
     * Writes {@code $robotraconteur-robdef} with the service definitions used by the document.
     * Default false.
     *
     * @param embed true to embed service definitions
     */
    public void setEmbedServiceDefinitions(boolean embed)
    {
        innercodec.setEmbedServiceDefinitions(embed);
    }

    /**
     * Gets whether service definitions are embedded in documents.
     *
     * @return true if service definitions are embedded
     */
    public boolean getEmbedServiceDefinitions()
    {
        return innercodec.getEmbedServiceDefinitions();
    }

    /**
     * Uses the {@code $robotraconteur-robdef} of decoded documents for types the codec does not
     * have. Default true. Set to false for documents that are not trusted to supply types.
     *
     * @param use false to ignore {@code $robotraconteur-robdef} when decoding
     */
    public void setUseEmbeddedServiceDefinitions(boolean use)
    {
        innercodec.setUseEmbeddedServiceDefinitions(use);
    }

    /**
     * Gets whether the service definitions embedded in decoded documents are used.
     *
     * @return true if embedded service definitions are used
     */
    public boolean getUseEmbeddedServiceDefinitions()
    {
        return innercodec.getUseEmbeddedServiceDefinitions();
    }

    private MessageElement pack(Object value)
    {
        return MessageElementUtil.newMessageElementDispose("value", node.packVarType(value));
    }

    /**
     * Encodes a value as JSON, without the document root. Use for values whose type is known to the
     * reader, such as function arguments.
     *
     * @param value the value
     * @param type the type of the value as a type string, with named types fully qualified
     * @return the JSON value
     */
    public String encodeValue(Object value, String type)
    {
        MessageElement el = pack(value);
        try
        {
            return innercodec.encodeValue(el, type);
        }
        finally
        {
            el.delete();
        }
    }

    /**
     * Decodes a JSON value of a known type, without the document root.
     *
     * @param <T> the type of the returned value
     * @param json the value in plain form or as an envelope
     * @param type the type of the value as a type string, with named types fully qualified
     * @return the value
     */
    @SuppressWarnings("unchecked") public <T> T decodeValue(String json, String type)
    {
        return (T)node.unpackVarTypeDispose(innercodec.decodeValue(json, type));
    }

    /**
     * Encodes a value as a JSON document.
     *
     * @param value the value
     * @param type the type of the value as a type string, with named types fully qualified
     * @return the JSON document
     */
    public String encodeDocument(Object value, String type)
    {
        MessageElement el = pack(value);
        try
        {
            return innercodec.encodeDocument(el, type);
        }
        finally
        {
            el.delete();
        }
    }

    /**
     * Decodes a JSON document to a value and its type.
     *
     * @param <T> the type of the returned value
     * @param json the JSON document
     * @return the value and its type
     */
    @SuppressWarnings("unchecked") public <T> Document<T> decodeDocument(String json)
    {
        WrappedJsonDecodedDocument doc = innercodec.decodeDocument(json);
        try
        {
            String type = doc.getType();
            T value = (T)node.unpackVarTypeDispose(doc.getValue());
            return new Document<T>(value, type);
        }
        finally
        {
            doc.delete();
        }
    }

    /**
     * Encodes a message as a JSON document with {@code $type} {@code $message}.
     *
     * @param m the message
     * @return the JSON document
     */
    public String encodeMessage(Message m)
    {
        return innercodec.encodeMessage(m);
    }

    /**
     * Encodes a message entry as a JSON document with {@code $type} {@code $messageentry}.
     *
     * @param m the message entry
     * @return the JSON document
     */
    public String encodeMessageEntry(MessageEntry m)
    {
        return innercodec.encodeMessageEntry(m);
    }

    /**
     * Encodes a message element as a JSON document with {@code $type} {@code $messageelement}.
     *
     * @param m the message element
     * @return the JSON document
     */
    public String encodeMessageElement(MessageElement m)
    {
        return innercodec.encodeMessageElement(m);
    }

    /**
     * Decodes a JSON document with {@code $type} {@code $message}.
     *
     * @param json the JSON document
     * @return the message
     */
    public Message decodeMessage(String json)
    {
        return innercodec.decodeMessage(json);
    }

    /**
     * Decodes a JSON document with {@code $type} {@code $messageentry}.
     *
     * @param json the JSON document
     * @return the message entry
     */
    public MessageEntry decodeMessageEntry(String json)
    {
        return innercodec.decodeMessageEntry(json);
    }

    /**
     * Decodes a JSON document with {@code $type} {@code $messageelement}.
     *
     * @param json the JSON document
     * @return the message element
     */
    public MessageElement decodeMessageElement(String json)
    {
        return innercodec.decodeMessageElement(json);
    }

    /** Releases the native codec. The codec cannot be used afterward. */
    public synchronized void delete()
    {
        if (innercodec != null)
        {
            innercodec.delete();
            innercodec = null;
        }
    }
}
