from __future__ import absolute_import

import base64
import gc
import os
import pickle
import subprocess
import sys
import time
import weakref

import numpy as np

import RobotRaconteur as RR
from RobotRaconteur import RobotRaconteurPythonDataTypes as _dt
from RobotRaconteur.RobotRaconteurPythonUtil import PackMessageElement, UnpackMessageElement

# cSpell: ignore tobytes

_TS1 = "com.robotraconteur.testing.TestService1"


def _assert_equal(a, b, path="value"):
    if isinstance(a, RR.RobotRaconteurStructure):
        assert type(a).__name__ == type(b).__name__, path
        assert list(type(a).__slots__) == list(type(b).__slots__), path
        for f in type(a).__slots__:
            _assert_equal(getattr(a, f), getattr(b, f), path + "." + f)
    elif isinstance(a, np.ndarray):
        assert isinstance(b, np.ndarray), path
        assert a.dtype == b.dtype and a.shape == b.shape, path
        assert a.tobytes() == b.tobytes(), path
    elif isinstance(a, dict):
        assert sorted(a.keys()) == sorted(b.keys()), path
        for k in a:
            _assert_equal(a[k], b[k], "%s[%r]" % (path, k))
    elif isinstance(a, list):
        assert len(a) == len(b), path
        for i, (a1, b1) in enumerate(zip(a, b)):
            _assert_equal(a1, b1, "%s[%d]" % (path, i))
    elif isinstance(a, RR.VarValue):
        assert a.datatype == b.datatype, path
        _assert_equal(a.data, b.data, path + ".data")
    else:
        assert a == b, path


def _new_teststruct1(node):
    s = node.NewStructure(_TS1 + ".teststruct1")
    s.dat1 = np.array([1.5, -2.25, 1e300])
    s.str2 = u"hello \u00ff"
    s.vec3 = {1: "one", -5: "minus five"}
    s.dict4 = {"a": "b"}
    s.list5 = ["x", "y"]
    s2 = node.NewStructure(_TS1 + ".teststruct2")
    s2.mydat = np.array([4.0, 5.0])
    s.struct1 = s2
    s3 = node.NewStructure(_TS1 + ".teststruct2")
    s3.mydat = np.array([6.0])
    s.dstruct2 = {"k": s3}
    s.lstruct3 = [s2, s3]
    s.multidimarray = np.arange(6, dtype=np.float64).reshape((2, 3), order="F")
    s.var3 = RR.VarValue(np.array([1, 2, 3], dtype=np.int32), "int32[]")
    return s


def test_pickle_structure_roundtrip(test_server_node_config):
    node = test_server_node_config.node
    s = _new_teststruct1(node)
    for protocol in range(pickle.HIGHEST_PROTOCOL + 1):
        s2 = pickle.loads(pickle.dumps(s, protocol))
        # Same definition and class still alive: the cached class is reused
        assert type(s2) is type(s)
        _assert_equal(s, s2)


def test_pickle_structure_pack_after_unpickle(test_server_node_config):
    node = test_server_node_config.node
    s = _new_teststruct1(node)
    s2 = pickle.loads(pickle.dumps(s, 2))
    type1 = _TS1 + ".teststruct1"
    m = PackMessageElement(s2, type1, None, node)
    s3 = UnpackMessageElement(m, type1, None, node)
    _assert_equal(s, s3)


def test_pickle_structure_other_process(test_server_node_config):
    # Unpickle in a new process that has no node and no registered service types, then pickle it back
    node = test_server_node_config.node
    s = _new_teststruct1(node)
    data = base64.b64encode(pickle.dumps(s, 2)).decode("ascii")
    script = (
        "import base64, pickle, sys\n"
        "import RobotRaconteur as RR\n"
        "s = pickle.loads(base64.b64decode(sys.argv[1]))\n"
        "assert isinstance(s, RR.RobotRaconteurStructure)\n"
        "assert s.struct1.mydat[1] == 5.0 and s.var3.datatype == 'int32[]'\n"
        "sys.stdout.write(base64.b64encode(pickle.dumps(s, 2)).decode('ascii'))\n"
    )
    out = subprocess.check_output([sys.executable, "-c", script, data], env=os.environ.copy())
    s2 = pickle.loads(base64.b64decode(out.strip()))
    _assert_equal(s, s2)
    m = PackMessageElement(s2, _TS1 + ".teststruct1", None, node)
    _assert_equal(s, UnpackMessageElement(m, _TS1 + ".teststruct1", None, node))


def test_pickle_varvalue_and_memory():
    v = RR.VarValue("hello", "string")
    v2 = pickle.loads(pickle.dumps(v, 0))
    assert v2.data == "hello" and v2.datatype == "string"
    a = RR.ArrayMemory(np.array([1, 2, 3], dtype=np.int16))
    a2 = pickle.loads(pickle.dumps(a, 0))
    assert a2.memory.tolist() == [1, 2, 3]
    m = RR.MultiDimArrayMemory(np.ones((2, 2)))
    m2 = pickle.loads(pickle.dumps(m, 0))
    assert tuple(m2.Dimensions) == (2, 2)


def test_structure_type_reused(test_server_node_config):
    node = test_server_node_config.node
    t1 = node.GetStructureType(_TS1 + ".teststruct1")
    t2 = node.GetStructureType(_TS1 + ".teststruct1")
    assert t1 is t2
    assert isinstance(node.NewStructure(_TS1 + ".teststruct1"), t1)


_LEAK_ROBDEF = "service experimental.pickle_leak_test\n\n" + "\n".join(
    "struct leak%d\n    field double a\n    field double[] b%d\n    field string{list} c\nend\n" % (i, i)
    for i in range(50))


def test_structure_type_cache_does_not_leak():
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceType(_LEAK_ROBDEF)
        refs = []
        for i in range(50):
            s = node.NewStructure("experimental.pickle_leak_test.leak%d" % i)
            s.a = float(i)
            s2 = pickle.loads(pickle.dumps(s, 2))
            assert s2.a == float(i)
            refs.append(weakref.ref(type(s)))
            del s, s2
        # gc.collect() does nothing if another thread is already collecting, so try again for a few seconds
        for _ in range(100):
            gc.collect()
            if all(r() is None for r in refs):
                break
            time.sleep(0.05)
        assert all(r() is None for r in refs)
        with _dt._structure_type_cache_lock:
            names = [k[0] for k in list(_dt._structure_type_cache.keys())] + \
                [k[0] for k in list(_dt._structure_type_fields_cache.keys())]
        assert not any("pickle_leak_test" in n for n in names)
    finally:
        node.Shutdown()


def test_pickle_live_client_structure(test_server_node_config):
    # Structure types pulled from a live client connection
    from RobotRaconteur.Client import RRN
    from .ServiceTest2 import ServiceTest2_fill_teststruct3

    c = RRN.ConnectService(test_server_node_config.get_service_url("RobotRaconteurTestService"))
    try:
        s = c.struct1
        assert isinstance(s, RR.RobotRaconteurStructure)
        s2 = pickle.loads(pickle.dumps(s, 2))
        _assert_equal(s, s2)
        # The service setter expects different data, so pack it with the client's pulled type instead of sending it
        m = PackMessageElement(s2, _TS1 + ".teststruct1", c, RRN)
        _assert_equal(s, UnpackMessageElement(m, _TS1 + ".teststruct1", c, RRN))
    finally:
        RRN.DisconnectService(c)

    # teststruct3 has pods, namedarrays, and varvalues. The service setter verifies the received value
    c = RRN.ConnectService(test_server_node_config.get_service_url("RobotRaconteurTestService2"))
    try:
        s = ServiceTest2_fill_teststruct3(RRN, 858362, c)
        for protocol in range(pickle.HIGHEST_PROTOCOL + 1):
            s2 = pickle.loads(pickle.dumps(s, protocol))
            _assert_equal(s, s2)
            c.teststruct3_prop = s2
    finally:
        RRN.DisconnectService(c)
