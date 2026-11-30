import RobotRaconteur as RR
import socket
import threading

import rr_wire as w
from surface_util import start_tcp_server, start_tcp_client, tcp_url

# A peer that stops reading must not stall the node. EndpointCheckCapability is answered on a thread pool thread
# before any authentication; if the reply waits for the peer to read it, a peer that never reads can hold every pool
# thread and the node stops serving all other clients (and its own heartbeats).

_robdef = """
service experimental.surface_stalled_reader

object obj
    property int32 p
end
"""

MessageEntryType_ConnectClient = 107
MessageEntryType_EndpointCheckCapability = 501

_peer = "3b5d2c71-7a1e-4e0b-9b8f-2d6c4e1a9f55"
_peer_ep = 5151


class _obj_impl(object):
    def __init__(self):
        self.p = 7


def test_stalled_reader_does_not_block_thread_pool():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_stalled_reader.obj")
    client = None
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4096)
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

        # Stop reading. Each reply echoes the member name, so the replies fill the socket buffers quickly
        big_name = "x" * 60000
        req = w.message([w.entry(MessageEntryType_EndpointCheckCapability, big_name, service_path="svc")],
                        sender=_peer, receiver=server_id, sender_ep=_peer_ep, receiver_ep=server_ep)
        stop = threading.Event()

        def flood():
            try:
                for _ in range(400):
                    if stop.is_set():
                        return
                    s.sendall(req)
            except OSError:
                pass

        th = threading.Thread(target=flood)
        th.daemon = True
        th.start()
        th.join(15)

        # Another client must still be served
        client, _ = start_tcp_client()
        client.RequestTimeout = 5
        result = []

        def use():
            try:
                c = client.ConnectService(tcp_url(port, "svc"))
                result.append(c.p)
            except Exception as e:
                result.append(e)

        th2 = threading.Thread(target=use)
        th2.daemon = True
        th2.start()
        th2.join(20)
        stop.set()
        assert result == [7], result
    finally:
        s.close()
        if client is not None:
            client.Shutdown()
        server.Shutdown()
