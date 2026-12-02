import socket
import threading

import rr_wire as w
from surface_util import start_tcp_server

# A client has at most one protocol request (StreamOp, EndpointCheckCapability) outstanding on a connection: it waits
# for the reply before it sends the next. A peer that keeps sending them without reading the replies made the node
# queue one reply per request, so the queue (and memory) grew for as long as the peer kept sending. Once a protocol
# reply is still waiting to be written when the next one is queued, the peer has broken that rule and the node must
# close the connection.

_robdef = """
service experimental.surface_protocol_reply

object obj
    property int32 p
end
"""

MessageEntryType_ConnectClient = 107
MessageEntryType_EndpointCheckCapability = 501

_peer = "6f1c3e2a-9d4b-4c8e-a7f1-3b2d5e6c7a81"
_peer_ep = 6262


class _obj_impl(object):
    def __init__(self):
        self.p = 7


def _connect(port, connect_client):
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4096)
    s.settimeout(10)
    s.connect(("127.0.0.1", port))
    s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection")], sender=_peer))
    ret = w.recv_message(s)
    assert ret["entries"][0]["error"] == 0, ret
    if not connect_client:
        return s, None, None
    s.sendall(w.message([w.entry(MessageEntryType_ConnectClient, "", service_path="svc", request_id=1)],
                        sender=_peer, sender_ep=_peer_ep))
    ret = w.recv_message(s)
    assert ret["entries"][0]["error"] == 0, ret
    return s, ret["sender"], ret["sender_ep"]


def _flood_then_expect_close(s, req):
    """Send req repeatedly without reading, then drain: the node must close the connection."""
    def flood():
        try:
            for _ in range(400):
                s.sendall(req)
        except OSError:
            pass

    th = threading.Thread(target=flood)
    th.daemon = True
    th.start()
    th.join(15)

    s.settimeout(5)
    closed = False
    try:
        while True:
            if not s.recv(65536):
                closed = True
                break
    except (ConnectionResetError, BrokenPipeError):
        closed = True
    except socket.timeout:
        pass
    assert closed, "the node kept the connection open and kept queuing protocol replies"


def test_endpoint_check_capability_flood_closes_connection():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_protocol_reply.obj")
    s = None
    try:
        s, server_id, server_ep = _connect(port, True)
        req = w.message([w.entry(MessageEntryType_EndpointCheckCapability, "x" * 60000, service_path="svc")],
                        sender=_peer, receiver=server_id, sender_ep=_peer_ep, receiver_ep=server_ep)
        _flood_then_expect_close(s, req)
    finally:
        if s is not None:
            s.close()
        server.Shutdown()


def test_streamop_flood_closes_connection():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_protocol_reply.obj")
    s = None
    try:
        s, _, _ = _connect(port, False)
        # An unknown StreamOp command is answered with an error that echoes the command name
        req = w.message([w.entry(w.MessageEntryType_StreamOp, "x" * 60000)], sender=_peer)
        _flood_then_expect_close(s, req)
    finally:
        if s is not None:
            s.close()
        server.Shutdown()
