import RobotRaconteur as RR
import socket
import ssl

import rr_wire as w

# After STARTTLS, a TcpTransportConnection binds the connection to the sender NodeID given in the STARTTLS request
# and must reject (with NodeNotFound, without processing) any later message that claims a different sender NodeID.
# A scripted peer sends the Message2 requests by hand; it does not need a client certificate.

_robdef = """
service experimental.surface_tls_sender

object obj
    property int32 p
end
"""


class _obj_impl(object):
    def __init__(self):
        self.p = 0


_node_a = "6a0d8f63-58c8-4d1b-9f39-2b1e8f6b8a01"
_node_b = "6a0d8f63-58c8-4d1b-9f39-2b1e8f6b8a02"


def _object_type_name_request(sender, request_id):
    return w.message([w.entry(w.MessageEntryType_ObjectTypeName, "", service_path="tlssender",
                              request_id=request_id)], sender=sender)


def test_tls_rejects_message_with_other_sender_nodeid():
    server = RR.RobotRaconteurNode()
    server.Init()
    with RR.SecureServerNodeSetup("testprog_tls1", 0, node=server) as setup:
        server.RegisterServiceType(_robdef)
        server.RegisterService("tlssender", "experimental.surface_tls_sender.obj", _obj_impl())
        port = setup.tcp_transport.GetListenPort()

        raw = socket.create_connection(("127.0.0.1", port), timeout=10)
        try:
            raw.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "STARTTLS")], sender=_node_a))
            ret = w.recv_message(raw)
            assert ret["entries"][0]["type"] == w.MessageEntryType_StreamOpRet
            assert ret["entries"][0]["member_name"] == "STARTTLS"
            assert ret["entries"][0]["error"] == 0

            ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
            ctx.check_hostname = False
            ctx.verify_mode = ssl.CERT_NONE
            tls = ctx.wrap_socket(raw)

            # A message claiming another sender is answered with NodeNotFound and not processed
            tls.sendall(_object_type_name_request(_node_b, 1))
            ret = w.recv_message(tls)
            e = ret["entries"][0]
            assert e["type"] == w.MessageEntryType_ObjectTypeNameRet
            assert e["request_id"] == 1
            assert e["error"] == w.MessageErrorType_NodeNotFound
            assert e["elements"].get("errorname") == "RobotRaconteur.NodeNotFound"
            assert "objecttype" not in e["elements"]

            # The connection stays usable for the NodeID it was bound to
            tls.sendall(_object_type_name_request(_node_a, 2))
            ret = w.recv_message(tls)
            e = ret["entries"][0]
            assert e["request_id"] == 2
            assert e["error"] == w.MessageErrorType_None, e
            assert e["elements"].get("objecttype") == "experimental.surface_tls_sender.obj"
            tls.close()
        finally:
            raw.close()
