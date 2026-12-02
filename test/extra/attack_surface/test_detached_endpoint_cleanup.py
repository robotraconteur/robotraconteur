import socket
import uuid

import RobotRaconteur as RR

import rr_wire as w
from surface_util import start_tcp_server, wait_for

# Server endpoints are not reattached to a new transport connection (ReconnectClient is reserved and not handled), but
# an endpoint whose connection closed without DisconnectClient stayed registered until EndpointInactivityTimeout
# (600 s by default). An unauthenticated peer could loop connect -> ConnectClient -> drop and accumulate endpoints,
# outside MaxConnectionCount, each firing ClientConnected. Endpoints without a transport connection must be removed
# soon. A second ConnectClient on one connection also created and registered an extra endpoint (firing
# ClientConnected) before the transport refused it; it must be refused before the endpoint is created.

_robdef = """
service experimental.surface_detached_endpoint

object obj
    property int32 x
end
"""

MessageEntryType_ConnectClient = 107

_peer = str(uuid.uuid4())


class _obj_impl(object):
    def __init__(self):
        self.x = 1


def _connect_client(port, sender_ep, duplicate=False):
    s = socket.create_connection(("127.0.0.1", port), timeout=10)
    try:
        s.sendall(w.message([w.entry(w.MessageEntryType_StreamOp, "CreateConnection")], sender=_peer))
        ret = w.recv_message(s)
        assert ret["entries"][0]["error"] == 0, ret
        s.sendall(w.message([w.entry(MessageEntryType_ConnectClient, "", service_path="svc", request_id=1)],
                            sender=_peer, sender_ep=sender_ep))
        ret = w.recv_message(s)
        assert ret["entries"][0]["error"] == 0, ret
        if duplicate:
            # Address it with the connection's own endpoint pair so it passes the transport's endpoint check. The
            # transport must refuse it without creating a second server endpoint, and close the connection
            s.sendall(w.message([w.entry(MessageEntryType_ConnectClient, "", service_path="svc", request_id=2)],
                                sender=_peer, sender_ep=sender_ep, receiver=ret["sender"],
                                receiver_ep=ret["sender_ep"]))
            closed = False
            try:
                while True:
                    w.recv_message(s)
            except (EOFError, OSError):
                closed = True
            assert closed
    finally:
        s.close()


def test_dropped_connections_release_server_endpoints():
    server, _, port, ctx = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_detached_endpoint.obj")
    try:
        assert server.EndpointInactivityTimeout == 600
        connected = []
        disconnected = []

        def listener(ctx1, code, param):
            if code == RR.ServerServiceListenerEventType_ClientConnected:
                connected.append(param)
            elif code == RR.ServerServiceListenerEventType_ClientDisconnected:
                disconnected.append(param)
        ctx.AddServerServiceListener(listener)

        for i in range(3):
            _connect_client(port, 100 + i)
        _connect_client(port, 200, duplicate=True)

        assert wait_for(lambda: len(connected) >= 4)
        # One server endpoint per connection: the repeated ConnectClient did not create another
        assert len(connected) == 4, connected
        # Cleanup runs every 5 s; the endpoints must go well before the 600 s inactivity timeout
        assert wait_for(lambda: len(disconnected) == len(connected), timeout=40), (connected, disconnected)
    finally:
        server.Shutdown()
