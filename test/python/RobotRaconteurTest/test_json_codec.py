from RobotRaconteur.Client import *
from RobotRaconteur.RobotRaconteurPythonUtil import PackMessageElement
import RobotRaconteur as RR
import numpy as np
import json
import pytest

_robdef = """service experimental.json_py_test
stdver 0.10

enum testenum
    a = 1,
    b = 5
end

namedarray vec3
    field double x
    field double y
    field double z
end

pod testpod
    field double a
    field int32[3] b
    field vec3 v
end

struct teststruct
    field string s
    field double[] d
    field int32 i
    field testenum e
    field vec3 v
    field testpod p
    field varvalue vv
    field teststruct{list} children
    field string{int32} m
end

object testobj
    property double p
end
"""

_ns = "experimental.json_py_test"


@pytest.fixture
def node(request):
    # addfinalizer, not yield: the pytest of older platforms does not support yield fixtures
    n = RR.RobotRaconteurNode()
    n.Init()
    n.RegisterServiceType(_robdef)
    request.addfinalizer(n.Shutdown)
    return n


def _roundtrip(node, value, type1):
    codec = RR.JsonCodec(node)
    j = codec.EncodeValue(value, type1)
    json.loads(j)
    v2 = codec.DecodeValue(j, type1)
    doc = codec.EncodeDocument(value, type1)
    root = json.loads(doc)
    assert root["$type"] == type1
    v3, t3 = codec.DecodeDocument(doc)
    assert t3 == type1
    return j, v2, v3


def test_json_numbers(node):
    j, v2, v3 = _roundtrip(node, 1.5, "double")
    assert j == "1.5"
    assert v2 == 1.5 and v3 == 1.5

    a = np.array([1, 2, 3], dtype=np.int32)
    j, v2, v3 = _roundtrip(node, a, "int32[]")
    assert j == "[1,2,3]"
    np.testing.assert_array_equal(v2, a)
    np.testing.assert_array_equal(v3, a)

    j, v2, _ = _roundtrip(node, np.array([1.0, 2.5]), "double[2]")
    np.testing.assert_array_equal(v2, [1.0, 2.5])

    c = np.array([1 + 2j, 3 - 4j], dtype=np.complex128)
    _, v2, _ = _roundtrip(node, c, "cdouble[]")
    np.testing.assert_array_equal(v2, c)

    _, v2, _ = _roundtrip(node, True, "bool")
    assert bool(v2) is True

    _, v2, _ = _roundtrip(node, -(2**63), "int64")
    assert v2 == -(2**63)

    m = np.arange(6, dtype=np.float64).reshape((2, 3), order="F")
    _, v2, v3 = _roundtrip(node, m, "double[*]")
    np.testing.assert_array_equal(v2, m)
    np.testing.assert_array_equal(v3, m)


def test_json_strings_containers(node):
    # Non-ASCII text, as UTF-8 JSON
    s = u"hello \u00e9 \u65e5\u672c"
    j, v2, _ = _roundtrip(node, s, "string")
    assert v2 == s

    _, v2, _ = _roundtrip(node, ["a", "b"], "string{list}")
    assert v2 == ["a", "b"]

    _, v2, _ = _roundtrip(node, {1: "a", 5: "b"}, "string{int32}")
    assert v2 == {1: "a", 5: "b"}

    _, v2, _ = _roundtrip(node, {"k": np.array([1.0])}, "double[]{string}")
    np.testing.assert_array_equal(v2["k"], [1.0])

    _, v2, v3 = _roundtrip(node, None, "string{list}")
    assert v2 is None and v3 is None


def test_json_named_types(node):
    _, v2, _ = _roundtrip(node, 5, _ns + ".testenum")
    assert v2 == 5

    vdt = node.GetNamedArrayDType(_ns + ".vec3")
    va = np.zeros((2,), dtype=vdt)
    va[1]["x"] = 2.0
    _, v2, _ = _roundtrip(node, va, _ns + ".vec3[]")
    assert v2[1]["x"] == 2.0

    pdt = node.GetPodDType(_ns + ".testpod")
    p = np.zeros((1,), dtype=pdt)
    p[0]["a"] = 3.0
    p[0]["b"] = [1, 2, 3]
    _, v2, _ = _roundtrip(node, p, _ns + ".testpod")
    assert v2[0]["a"] == 3.0
    np.testing.assert_array_equal(v2[0]["b"], [1, 2, 3])

    s = node.NewStructure(_ns + ".teststruct")
    s.s = "abc"
    s.d = np.array([1.0, 2.0])
    s.i = 7
    s.e = 5
    s.v = np.zeros((1,), dtype=vdt)
    s.p = np.zeros((1,), dtype=pdt)
    s.vv = RR.VarValue(np.array([4, 5], dtype=np.uint8), "uint8[]")
    c = node.NewStructure(_ns + ".teststruct")
    c.s = "child"
    c.d = np.zeros((0,))
    c.i = 0
    c.e = 1
    c.v = np.zeros((1,), dtype=vdt)
    c.p = np.zeros((1,), dtype=pdt)
    s.children = [c]
    s.m = {2: "two"}
    j, v2, v3 = _roundtrip(node, s, _ns + ".teststruct")
    for v in (v2, v3):
        assert v.s == "abc"
        np.testing.assert_array_equal(v.d, [1.0, 2.0])
        assert v.i == 7
        assert v.e == 5
        assert v.vv.datatype == "uint8[]"
        np.testing.assert_array_equal(v.vv.data, [4, 5])
        assert v.children[0].s == "child"
        assert v.children[0].vv is None
        assert v.m == {2: "two"}


def test_json_varvalue(node):
    # The root type must be concrete: a varvalue is encoded with the type of its data
    vv = RR.VarValue(np.array([1.0, 2.0]), "double[]")
    with pytest.raises(RR.InvalidArgumentException):
        RR.JsonCodec(node).EncodeValue(vv, "varvalue")
    _, v2, _ = _roundtrip(node, vv.data, vv.datatype)
    np.testing.assert_array_equal(v2, [1.0, 2.0])

    # varvalue fields of structures are encoded with their type
    s = node.NewStructure(_ns + ".teststruct")
    s.vv = RR.VarValue("x", "string")
    _, v2, _ = _roundtrip(node, s, _ns + ".teststruct")
    assert v2.vv.datatype == "string"
    assert v2.vv.data == "x"


def test_json_options(node):
    a = np.array([1.0, 2.0, 3.0])
    codec = RR.JsonCodec(node)
    assert codec.Node is node
    assert not codec.UseBase64
    assert codec.Base64ArrayLengthThreshold == -1
    assert codec.Indent == -1
    assert not codec.EmbedServiceDefinitions

    codec.UseBase64 = True
    assert codec.UseBase64
    j = codec.EncodeValue(a, "double[]")
    assert "$b64value" in j
    np.testing.assert_array_equal(codec.DecodeValue(j, "double[]"), a)
    codec.UseBase64 = False
    codec.Base64ArrayLengthThreshold = 2
    assert codec.Base64ArrayLengthThreshold == 2
    assert "$b64value" in codec.EncodeValue(a, "double[]")
    codec.Base64ArrayLengthThreshold = 3
    assert "$b64value" not in codec.EncodeValue(a, "double[]")
    codec.Indent = 2
    assert codec.Indent == 2
    assert "\n" in codec.EncodeDocument(a, "double[]")
    codec.Indent = -1

    assert "$robotraconteur-robdef" not in json.loads(codec.EncodeDocument(5, _ns + ".testenum"))
    codec.EmbedServiceDefinitions = True
    assert codec.EmbedServiceDefinitions
    assert "$robotraconteur-robdef" in json.loads(codec.EncodeDocument(5, _ns + ".testenum"))

    # A definition added to the codec, as text or ServiceDefinition
    codec.AddServiceDefinition("service experimental.json_py_only\nstdver 0.10\n"
                               "struct s2\n    field double x\nend\n")
    el = codec.DecodeMessageElement(codec.EncodeMessageElement(
        PackMessageElement(np.array([1.0]), "double[] value", None, node)))
    assert el.ElementName == "value"


def test_json_wrapped_codec(node):
    codec = RR.WrappedJsonCodec(node)
    el = PackMessageElement(np.array([1.0, 2.0]), "double[] value", None, node)
    assert codec.EncodeValue(el, "double[]") == "[1.0,2.0]"
    el2 = codec.DecodeValue("[1.0,2.0]", "double[]", "myname")
    assert el2.ElementName == "myname"
    doc = codec.DecodeDocument(codec.EncodeDocument(el, "double[]"))
    assert doc.type == "double[]"
    assert doc.value.ElementName == "value"

    j = codec.EncodeMessageElement(el)
    el3 = codec.DecodeMessageElement(j)
    assert codec.EncodeMessageElement(el3) == j

    codec.SetIndent(0)
    assert codec.GetIndent() == 0

    # boost::string_ref parameters take Python strings
    assert RR.IsStringName("abc")
    assert not RR.IsStringName("1abc")


def test_json_errors(node):
    codec = RR.JsonCodec(node)
    with pytest.raises(RR.InvalidArgumentException):
        codec.DecodeValue("[1,", "double[]")
    with pytest.raises(RR.InvalidArgumentException):
        codec.DecodeValue('"abc"', "double[]")
    with pytest.raises(RR.ServiceDefinitionException):
        codec.EncodeValue(1, "experimental.not_registered.S")
    with pytest.raises(TypeError):
        codec.DecodeValue(1, "double")
    with pytest.raises(TypeError):
        RR.WrappedJsonCodec(node).DecodeValue(1, "double")


def test_json_embedded_definition_conflict(node):
    codec = RR.JsonCodec(node)
    assert codec.UseEmbeddedServiceDefinitions
    codec.EmbedServiceDefinitions = True
    doc = codec.EncodeDocument(5, _ns + ".testenum")
    # The same definition as the registered one is accepted
    assert codec.DecodeDocument(doc) == (5, _ns + ".testenum")

    # A document that changes a registered definition is rejected
    root = json.loads(doc)
    root["$robotraconteur-robdef"] = [_robdef.replace("    b = 5\n", "    b = 5,\n    c = 7\n")]
    root["$value"] = 7
    conflict = json.dumps(root)
    with pytest.raises(RR.InvalidArgumentException):
        codec.DecodeDocument(conflict)

    # Ignored when disabled: the registered definition is used
    codec.UseEmbeddedServiceDefinitions = False
    assert not codec.UseEmbeddedServiceDefinitions
    assert codec.DecodeDocument(doc) == (5, _ns + ".testenum")
    assert codec.DecodeDocument(conflict)[1] == _ns + ".testenum"


_pulled_robdef = """service experimental.json_py_pulled
stdver 0.10

struct pulledstruct
    field string s
    field int32[] a
end

object pulledobj
    property double p
end
"""


class _pulledobj_impl(object):
    def __init__(self):
        self.p = 1.0


def test_json_client_pulled_types():
    # A codec for a client finds the service types the client pulled; the client node does not
    # register them
    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("json_py_pulled_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_pulled_robdef)
    server.RegisterService("service1", "experimental.json_py_pulled.pulledobj", _pulledobj_impl())

    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    try:
        c = client.ConnectService("rr+intra:///?nodename=json_py_pulled_server&service=service1")
        typ = "experimental.json_py_pulled.pulledstruct"
        assert not client.IsServiceTypeRegistered("experimental.json_py_pulled")
        s = client.NewStructure(typ, c)
        s.s = "abc"
        s.a = np.array([1, 2], dtype=np.int32)

        with pytest.raises(Exception):
            RR.JsonCodec(client).EncodeValue(s, typ)

        codec = RR.JsonCodec(client, c)
        j = codec.EncodeValue(s, typ)
        s2 = codec.DecodeValue(j, typ)
        assert s2.s == "abc"
        np.testing.assert_array_equal(s2.a, [1, 2])
        codec.EmbedServiceDefinitions = True
        doc = codec.EncodeDocument(s, typ)
        assert any("experimental.json_py_pulled" in d for d in json.loads(doc)["$robotraconteur-robdef"])
        s3, t3 = codec.DecodeDocument(doc)
        assert t3 == typ
        assert s3.s == "abc"
        client.DisconnectService(c)
    finally:
        client.Shutdown()
        server.Shutdown()
