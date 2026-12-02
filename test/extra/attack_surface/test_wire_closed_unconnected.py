import socket
import struct
import threading
import time

import rr_wire as w
from surface_util import start_tcp_server, start_tcp_client

# A WireClosed message from the service for a wire member the client has not connected (or has already closed
# locally) must be ignored by the client. A rogue service, or a close that races a local close, can send it.

_robdef = """
service experimental.surface_wire_closed

object obj
    property int32 p
    wire int32 w [readonly]
end
"""

MessageEntryType_PropertyGetReq = 1111
MessageEntryType_WireClosed = 1167


class _obj_impl(object):
    def __init__(self):
        self.p = 5


class _BytesSock(object):
    def __init__(self, b):
        self.b = b
        self.p = 0

    def recv(self, n):
        d = self.b[self.p:self.p + n]
        self.p += len(d)
        return d


def _read_message(sock):
    head = w._recv_exact(sock, 8)
    size = struct.unpack("<I", head[4:8])[0]
    return head + w._recv_exact(sock, size - 8)


class _InjectProxy(object):
    """Forwards one client connection to the server message by message. When the client sends its first
    PropertyGetReq, sends the client a WireClosed for wire "w" that appears to come from the service."""

    def __init__(self, target_port):
        self.target_port = target_port
        self.listen = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.listen.bind(("127.0.0.1", 0))
        self.listen.listen(4)
        self.port = self.listen.getsockname()[1]
        self.lock = threading.Lock()
        self.injected = threading.Event()
        self.socks = []
        th = threading.Thread(target=self._accept)
        th.daemon = True
        th.start()

    def _accept(self):
        try:
            c, _ = self.listen.accept()
        except OSError:
            return
        s = socket.create_connection(("127.0.0.1", self.target_port))
        self.socks += [c, s]
        for a, b, inspect in ((c, s, True), (s, c, False)):
            th = threading.Thread(target=self._pump, args=(a, b, c, inspect))
            th.daemon = True
            th.start()

    def _pump(self, src, dst, client, inspect):
        try:
            while True:
                m = _read_message(src)
                with self.lock:
                    dst.sendall(m)
                if not inspect or self.injected.is_set() or struct.unpack("<H", m[8:10])[0] != 2:
                    continue
                h = w.recv_message(_BytesSock(m))
                if any(e["type"] == MessageEntryType_PropertyGetReq for e in h["entries"]):
                    inj = w.message([w.entry(MessageEntryType_WireClosed, "w", service_path="svc")],
                                    sender=h["receiver"], receiver=h["sender"], sender_ep=h["receiver_ep"],
                                    receiver_ep=h["sender_ep"])
                    with self.lock:
                        client.sendall(inj)
                    self.injected.set()
        except (OSError, EOFError, ValueError):
            pass

    def close(self):
        for x in [self.listen] + self.socks:
            try:
                x.close()
            except OSError:
                pass


def test_wire_closed_for_unconnected_wire_is_ignored():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_wire_closed.obj")
    proxy = _InjectProxy(port)

    def configure(t):
        # Message version 2 without the string table, so the proxy can read the endpoint pair
        t.DisableMessage4 = True
        t.DisableStringTable = True

    client, _ = start_tcp_client(configure)
    try:
        client.RequestTimeout = 5
        c = client.ConnectService("rr+tcp://127.0.0.1:%d/?service=svc" % proxy.port)
        assert c.p == 5
        assert proxy.injected.wait(5)
        time.sleep(0.5)
        # The client node must still work
        assert c.p == 5
    finally:
        client.Shutdown()
        proxy.close()
        server.Shutdown()
