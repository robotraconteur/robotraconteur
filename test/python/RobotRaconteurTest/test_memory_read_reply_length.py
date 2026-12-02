from RobotRaconteur.Client import *
import RobotRaconteur.RobotRaconteurPythonUtil as RRUtil
import numpy as np
import pytest

_ns = "com.robotraconteur.testing.TestService3."


def _capture_reply(monkeypatch, director, mem, buf, memorypos, bufferpos, count):
    # Read through the service and keep the reply the client received
    replies = []
    orig = director.UnpackReadResult

    def capture(self, res, bufferpos1, count1):
        replies.append(res)
        return orig(self, res, bufferpos1, count1)
    monkeypatch.setattr(director, "UnpackReadResult", capture)
    mem.Read(memorypos, buf, bufferpos, count)
    monkeypatch.setattr(director, "UnpackReadResult", orig)
    assert len(replies) == 1
    return replies[0]


def test_memory_read_reply_length(test_server_node_config, monkeypatch):
    # A pod/namedarray memory read reply with fewer elements than requested must raise
    # DataTypeException. A one-element reply was broadcast into the whole requested range.
    c = RRN.ConnectService(test_server_node_config.get_service_url("RobotRaconteurTestService2"))
    try:
        pod_dt = RRN.GetPodDType(_ns + "testpod2", c)
        na_dt = RRN.GetNamedArrayDType(_ns + "transform", c)
        for mem, director, dt in ((c.pod_m1, RRUtil.PodArrayMemoryClient_bufferdirector, pod_dt),
                                  (c.namedarray_m1, RRUtil.NamedArrayMemoryClient_bufferdirector, na_dt)):
            one = _capture_reply(monkeypatch, director, mem, np.zeros((1,), dtype=dt), 0, 0, 1)
            buf = np.zeros((8,), dtype=dt)
            b = director(buf, mem._type, mem._obj, mem._node)
            with pytest.raises(RR.DataTypeException):
                b.UnpackReadResult(one, 2, 3)
            three = _capture_reply(monkeypatch, director, mem, np.zeros((3,), dtype=dt), 0, 0, 3)
            b.UnpackReadResult(three, 2, 3)

        for mem, director, dt in ((c.pod_m2, RRUtil.PodMultiDimArrayMemoryClient_bufferdirector, pod_dt),
                                  (c.namedarray_m2, RRUtil.NamedMultiDimArrayMemoryClient_bufferdirector, na_dt)):
            one = _capture_reply(monkeypatch, director, mem, np.zeros((1, 1), dtype=dt), [0, 0], [0, 0], [1, 1])
            buf = np.zeros((4, 4), dtype=dt)
            b = director(buf, mem._type, mem._obj, mem._node)
            with pytest.raises(RR.DataTypeException):
                b.UnpackReadResult(one, [0, 0], [2, 2])
            two = _capture_reply(monkeypatch, director, mem, np.zeros((2, 2), dtype=dt), [0, 0], [0, 0], [2, 2])
            b.UnpackReadResult(two, [0, 0], [2, 2])
    finally:
        RRN.DisconnectService(c)
