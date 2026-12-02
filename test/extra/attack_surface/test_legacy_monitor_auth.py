import RobotRaconteur as RR
import socket
import struct

import rr_wire as w
from surface_util import start_tcp_server, start_tcp_client, tcp_url

# Monitor lock operations must honor requirevaliduser. The legacy ConnectClient request creates the server endpoint
# before any authentication, so a scripted peer that connects that way and then sends MonitorEnter,
# MonitorContinueEnter or MonitorExit must get PermissionDenied, and must not take the monitor lock.

_robdef = """
service experimental.surface_legacy_monitor

object obj
    property int32 p
end
"""

_authdata = "testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock"

MessageEntryType_ConnectClient = 107
MessageEntryType_ClientSessionOpReq = 1107
MessageEntryType_ClientSessionOpRet = 1108
MessageErrorType_PermissionDenied = 152


class _obj_impl(object):
    def __init__(self):
        self.p = 0
        self.enter_count = 0

    def RobotRaconteurMonitorEnter(self, timeout):
        self.enter_count += 1

    def RobotRaconteurMonitorExit(self):
        pass


_peer = "2f7c1b9e-0c44-4f5a-8e0d-3a6b5d7e9f11"
_peer_ep = 4242


def test_legacy_connect_monitor_ops_require_valid_user():
    obj = _obj_impl()
    policy = RR.ServiceSecurityPolicy(RR.PasswordFileUserAuthenticator(_authdata), {"requirevaliduser": "true"})
    server, _, port, _ = start_tcp_server(_robdef, "legacy", obj, "experimental.surface_legacy_monitor.obj",
                                          security=policy)
    client = None
    s = socket.create_connection(("127.0.0.1", port), timeout=10)
    try:
        s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection")], sender=_peer))
        ret = w.recv_message(s)
        assert ret["entries"][0]["type"] == w.MessageEntryType_StreamOpRet
        assert ret["entries"][0]["error"] == 0, ret

        s.sendall(w.message([w.entry(MessageEntryType_ConnectClient, "", service_path="legacy", request_id=1)],
                            sender=_peer, sender_ep=_peer_ep))
        ret = w.recv_message(s)
        assert ret["entries"][0]["error"] == 0, ret
        server_ep = ret["sender_ep"]
        server_id = ret["sender"]
        assert server_ep != 0

        request_id = 2
        for op, elements in (("MonitorEnter", [w.element("timeout", [1000])]),
                             ("MonitorContinueEnter", []),
                             ("MonitorExit", [])):
            s.sendall(w.message([w.entry(MessageEntryType_ClientSessionOpReq, op, service_path="legacy",
                                         request_id=request_id, elements=elements)],
                                sender=_peer, receiver=server_id, sender_ep=_peer_ep, receiver_ep=server_ep))
            ret = w.recv_message(s)
            e = ret["entries"][0]
            assert e["type"] == MessageEntryType_ClientSessionOpRet
            assert e["request_id"] == request_id
            assert e["error"] == MessageErrorType_PermissionDenied, (op, e)
            assert e["elements"].get("errorname") == "RobotRaconteur.PermissionDenied", (op, e)
            request_id += 1

        assert obj.enter_count == 0

        # An authenticated client can take the monitor lock right away
        client, _ = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "legacy"), "testuser1",
                                  {"password": RR.VarValue("testpass1", "string")})
        client.MonitorEnter(c, 5000)
        client.MonitorExit(c)
        assert obj.enter_count == 1
    finally:
        s.close()
        if client is not None:
            client.Shutdown()
        server.Shutdown()
