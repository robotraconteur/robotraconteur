import RobotRaconteur as RR
import pytest

from surface_util import start_tcp_server, start_tcp_client, tcp_url

# Client-side object type resolution (ClientContext::FindObjRef / VerifyObjectImplements2 / FindObjectType): a typed
# objref lookup for a type the returned object implements (directly, through another object, or through an imported
# service definition) succeeds, and a type it does not implement is refused.

_robdef_import = """
service experimental.surface_types_base

object base2
    property int32 a2
end
"""

_robdef = """
service experimental.surface_types

import experimental.surface_types_base

object base
    property int32 a
end

object mid
    implements base
    property int32 a
    property int32 m
end

object derived
    implements mid
    implements base
    implements experimental.surface_types_base.base2
    property int32 a
    property int32 m
    property int32 a2
    property int32 b
end

object unrelated
    property int32 u
end

object root
    objref base o
    objref base plain
    objref varobject vo
    objref unrelated un
end
"""


class _derived(object):
    def __init__(self):
        self.a = 1
        self.m = 2
        self.a2 = 3
        self.b = 4


class _base(object):
    def __init__(self):
        self.a = 5


class _unrelated(object):
    def __init__(self):
        self.u = 6


class _root(object):
    def __init__(self):
        self._d = _derived()
        self._b = _base()
        self._u = _unrelated()

    def get_o(self):
        return self._d, "experimental.surface_types.derived"

    def get_plain(self):
        return self._b, "experimental.surface_types.base"

    def get_vo(self):
        return self._d, "experimental.surface_types.derived"

    def get_un(self):
        return self._u, "experimental.surface_types.unrelated"


def _start():
    node = RR.RobotRaconteurNode()
    node.Init()
    t = RR.TcpTransport(node)
    t.StartServer(0, True)
    node.RegisterTransport(t)
    node.RegisterServiceTypes([_robdef_import, _robdef])
    node.RegisterService("types", "experimental.surface_types.root", _root())
    return node, t.GetListenPort()


_refused_cases = (("o", "experimental.surface_types.unrelated"),
                  ("plain", "experimental.surface_types.derived"),
                  ("un", "experimental.surface_types.base"),
                  ("o", "experimental.surface_types.nonexistent"),
                  ("o", "experimental.nonexistent_service.base"))


def test_typed_objref_resolution():
    server, port = _start()
    client = None
    try:
        client, _ = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "types"))
        # The Python binding exposes typed lookups only as _FindObjRefTyped on the inner stub
        inner = c.rrinnerstub

        # Types the object does not implement are refused (first lookup of each path)
        for path, t in _refused_cases:
            with pytest.raises(RR.RobotRaconteurException):
                inner._FindObjRefTyped(path, t)

        # Untyped: the client gets the object's actual type
        assert client.FindObjectType(c, "o") == "experimental.surface_types.derived"
        assert client.FindObjectType(c, "vo") == "experimental.surface_types.derived"
        assert c.get_o().b == 4

        # Typed lookups for implemented types
        for t in ("experimental.surface_types.derived", "experimental.surface_types.mid",
                  "experimental.surface_types.base", "experimental.surface_types_base.base2"):
            s = inner._FindObjRefTyped("o", t)
            assert s is not None, t
        assert inner._FindObjRefTyped("vo", "experimental.surface_types.base") is not None
        assert inner._FindObjRefTyped("plain", "experimental.surface_types.base") is not None

        # The connection is still usable afterwards
        assert c.get_plain().a == 5
    finally:
        if client is not None:
            client.Shutdown()
        server.Shutdown()


def test_typed_objref_on_cached_stub_checks_type():
    server, port = _start()
    client = None
    try:
        client, _ = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "types"))
        inner = c.rrinnerstub
        c.get_o()
        c.get_plain()
        c.get_un()
        for path, t in _refused_cases:
            with pytest.raises(RR.RobotRaconteurException):
                inner._FindObjRefTyped(path, t)
        # Implemented types still resolve from the cache
        assert inner._FindObjRefTyped("o", "experimental.surface_types.base") is not None
    finally:
        if client is not None:
            client.Shutdown()
        server.Shutdown()
