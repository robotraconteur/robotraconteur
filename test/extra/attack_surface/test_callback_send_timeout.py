import RobotRaconteur as RR
import socket
import threading

import rr_wire as w
from surface_util import start_tcp_server, start_tcp_client, tcp_url, wait_for

# A service function that calls a callback on its client synchronously (ServerContext::ProcessCallbackRequest) must
# give up after the request timeout even when the client stops reading. If the callback send waits for the write, a
# client that calls such a function from a thread pool thread and never reads holds every pool thread, and the node
# stops serving all other clients, also after that client disconnects.

_robdef = """
service experimental.surface_callback_send

object obj
    property int32 p
    function void trigger()
    callback void cb(double[] x)
end
"""

MessageEntryType_ConnectClient = 107
MessageEntryType_FunctionCallReq = 1121

_peer = "4c9e7a21-3b5d-4f6e-8a1c-2d3e4f5a6b7c"
_peer_ep = 8181


class _obj_impl(object):
    def __init__(self):
        self.p = 7
        self.cb = None
        self.calls = 0

    def trigger(self):
        self.calls += 1
        ep = RR.ServerEndpoint.GetCurrentEndpoint()
        # 1 MB, so the unread callbacks fill the socket buffers
        self.cb.GetClientFunction(ep)([1.0] * 125000)


def _connect_and_read(port, timeout):
    result = []

    def use():
        try:
            c, _ = start_tcp_client()
            clients.append(c)
            c.RequestTimeout = 5
            result.append(c.ConnectService(tcp_url(port, "svc")).p)
        except Exception as e:
            result.append(e)

    th = threading.Thread(target=use)
    th.daemon = True
    th.start()
    th.join(timeout)
    return result


clients = []


def test_callback_send_to_stalled_client_times_out():
    obj = _obj_impl()
    server, _, port, _ = start_tcp_server(_robdef, "svc", obj, "experimental.surface_callback_send.obj")
    server.RequestTimeout = 2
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

        # Call trigger more often than the node has pool threads, and stop reading
        for i in range(40):
            s.sendall(w.message([w.entry(MessageEntryType_FunctionCallReq, "trigger", service_path="svc",
                                         request_id=100 + i)],
                                sender=_peer, receiver=server_id, sender_ep=_peer_ep, receiver_ep=server_ep))

        # Every pool thread (20 by default) is in a callback to the stalled client
        assert wait_for(lambda: obj.calls >= 20, timeout=15), obj.calls

        # After the 2 s request timeout the callbacks give up and the node serves other clients again
        result = _connect_and_read(port, 20)
        print("other client:", result, flush=True)
        assert result == [7], result
    finally:
        s.close()
        for c in clients:
            c.Shutdown()
        server.Shutdown()
