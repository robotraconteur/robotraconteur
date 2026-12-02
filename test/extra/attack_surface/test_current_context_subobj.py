import RobotRaconteur as RR
import socket

import rr_wire as w
from surface_util import start_tcp_server

# ServerContext::GetObjectSkel set the current service path and server context around the parent's sub-object getter
# and then cleared them, so the member handler that ran next on the same request found no current server context
# when the first request for a sub-object path was a member call (until its skel was cached). They must be restored
# instead. A Robot Raconteur client asks for the object type first, which creates the skel, so the test sends the
# function call directly.

_robdef = """
service experimental.surface_current_context

object root
    objref sub sub
end

object sub
    function string path()
end
"""


class _sub_impl(object):
    def path(self):
        return RR.ServerContext.GetCurrentServicePath()


class _root_impl(object):
    def __init__(self):
        self._sub = _sub_impl()

    def get_sub(self):
        return self._sub, "experimental.surface_current_context.sub"


MessageEntryType_ConnectClient = 107
MessageEntryType_FunctionCallReq = 1121

_peer = "2c8e4f1a-6b3d-4e9a-a7c5-3d1e8f0b2a64"
_peer_ep = 8181


def test_current_service_path_on_first_sub_object_request():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _root_impl(), "experimental.surface_current_context.root")
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(10)
    s.connect(("127.0.0.1", port))
    try:
        s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection")], sender=_peer))
        ret = w.recv_message(s)
        assert ret["entries"][0]["error"] == 0, ret
        s.sendall(w.message([w.entry(MessageEntryType_ConnectClient, "", service_path="svc", request_id=1)],
                            sender=_peer, sender_ep=_peer_ep))
        ret = w.recv_message(s)
        assert ret["entries"][0]["error"] == 0, ret
        server_ep = ret["sender_ep"]
        server_id = ret["sender"]
        for request_id in (2, 3):
            s.sendall(w.message([w.entry(MessageEntryType_FunctionCallReq, "path", service_path="svc.sub",
                                         request_id=request_id)],
                                sender=_peer, receiver=server_id, sender_ep=_peer_ep, receiver_ep=server_ep))
            ret = w.recv_message(s)
            e = ret["entries"][0]
            assert e["error"] == 0, e
            assert e["elements"]["return"] == "svc.sub"
    finally:
        s.close()
        server.Shutdown()
