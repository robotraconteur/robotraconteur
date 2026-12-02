import RobotRaconteur as RR
import pytest

# Regression test: ClientContext::AsyncFindObjRef returned an already cached stub for a typed objref lookup without
# checking the requested type, so after the object had been accessed once, a typed lookup for a type the object does
# not implement (or that does not exist) succeeded with a stub of the wrong type. A first lookup refused it.

_robdef = """
service experimental.findobjref_typed_cached

object base
    property int32 a
end

object derived
    implements base
    property int32 a
    property int32 b
end

object unrelated
    property int32 u
end

object root
    objref base o
    objref base plain
    objref unrelated un
end
"""


class _derived(object):
    def __init__(self):
        self.a = 1
        self.b = 2


class _base(object):
    def __init__(self):
        self.a = 3


class _unrelated(object):
    def __init__(self):
        self.u = 4


class _root(object):
    def __init__(self):
        self._d = _derived()
        self._b = _base()
        self._u = _unrelated()

    def get_o(self):
        return self._d, "experimental.findobjref_typed_cached.derived"

    def get_plain(self):
        return self._b, "experimental.findobjref_typed_cached.base"

    def get_un(self):
        return self._u, "experimental.findobjref_typed_cached.unrelated"


_refused = (("o", "experimental.findobjref_typed_cached.unrelated"),
            ("plain", "experimental.findobjref_typed_cached.derived"),
            ("un", "experimental.findobjref_typed_cached.base"),
            ("o", "experimental.findobjref_typed_cached.nonexistent"),
            ("o", "experimental.findobjref_typed_cached_missing.base"))


@pytest.mark.parametrize("cached", [False, True], ids=["first_lookup", "cached_stub"])
def test_findobjref_typed_checks_type(cached):
    server = RR.RobotRaconteurNode()
    server.Init()
    client = RR.RobotRaconteurNode()
    client.Init()
    try:
        st = RR.IntraTransport(server)
        server.RegisterTransport(st)
        st.StartServer()
        server.RegisterServiceType(_robdef)
        server.RegisterService("svc", "experimental.findobjref_typed_cached.root", _root())
        ct = RR.IntraTransport(client)
        client.RegisterTransport(ct)

        c = client.ConnectService("rr+intra:///?nodeid=%s&service=svc" % server.NodeID.ToString("D"))
        inner = c.rrinnerstub
        if cached:
            assert c.get_o().b == 2
            assert c.get_plain().a == 3
            assert c.get_un().u == 4

        for path, t in _refused:
            with pytest.raises(RR.RobotRaconteurException):
                inner._FindObjRefTyped(path, t)

        # Implemented types still resolve, from the cache or not
        s = inner._FindObjRefTyped("o", "experimental.findobjref_typed_cached.base")
        assert s is not None
        s = inner._FindObjRefTyped("plain", "experimental.findobjref_typed_cached.base")
        assert s is not None
        assert c.get_o().a == 1
    finally:
        client.Shutdown()
        server.Shutdown()
