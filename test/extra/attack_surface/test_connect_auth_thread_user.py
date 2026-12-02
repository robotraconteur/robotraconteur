import RobotRaconteur as RR
import socket

import rr_wire as w
from surface_util import start_tcp_client, tcp_url

# A combined connect authenticates the new client on a node thread pool thread. The authenticated user must not stay
# on that thread: an unauthenticated ObjectTypeName request for a sub-object of a requirevaliduser service, handled
# later on the same thread, must still be refused.

_robdef = """
service experimental.surface_connect_thread_user

object root
    property int32 p
    objref sub o
end

object sub
    property int32 q
end
"""

_authdata = "testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"

MessageErrorType_ObjectNotFound = 4

_peer = "6a1f0f2c-2c8e-4b8f-9d1e-5c2b7a9e4d33"


class _sub_impl(object):
    def __init__(self):
        self.q = 0


class _root_impl(object):
    def __init__(self):
        self.p = 0
        self.o_gets = 0
        self._o = _sub_impl()

    def get_o(self):
        self.o_gets += 1
        return self._o, "experimental.surface_connect_thread_user.sub"


def _object_type_name(port, path):
    s = socket.create_connection(("127.0.0.1", port), timeout=10)
    try:
        s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection")], sender=_peer))
        ret = w.recv_message(s)
        assert ret["entries"][0]["type"] == w.MessageEntryType_StreamOpRet
        assert ret["entries"][0]["error"] == 0, ret
        s.sendall(w.message([w.entry(w.MessageEntryType_ObjectTypeName, "", service_path=path, request_id=1)],
                            sender=_peer))
        ret = w.recv_message(s)
        e = ret["entries"][0]
        assert e["type"] == w.MessageEntryType_ObjectTypeNameRet
        return e
    finally:
        s.close()


def test_connect_does_not_leave_authenticated_user_on_thread():
    obj = _root_impl()
    policy = RR.ServiceSecurityPolicy(RR.PasswordFileUserAuthenticator(_authdata), {"requirevaliduser": "true"})

    # One pool thread, so the connect and the later request run on the same thread
    server = RR.RobotRaconteurNode()
    server.Init(1)
    client = None
    try:
        t = RR.TcpTransport(server)
        server.RegisterTransport(t)
        t.StartServer(0, True)
        port = t.GetListenPort()
        server.RegisterServiceType(_robdef)
        server.RegisterService("svc", "experimental.surface_connect_thread_user.root", obj, policy)
        assert server.ThreadPoolCount == 1

        # Unauthenticated: refused
        e = _object_type_name(port, "svc.o")
        assert e["error"] == MessageErrorType_ObjectNotFound, e
        assert obj.o_gets == 0

        client, _ = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "svc"), "testuser1",
                                  {"password": RR.VarValue("testpass1", "string")})

        # Still unauthenticated on a new connection after another client logged in
        e = _object_type_name(port, "svc.o")
        assert e["error"] == MessageErrorType_ObjectNotFound, e
        assert "objecttype" not in e["elements"], e
        assert obj.o_gets == 0

        # The authenticated client is not affected
        assert c.get_o().q == 0
        assert obj.o_gets == 1
    finally:
        if client is not None:
            client.Shutdown()
        # Shutdown asserts (in builds with assertions) that the pool has more than one thread
        server.ThreadPoolCount = 2
        server.Shutdown()
