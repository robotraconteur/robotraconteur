import RobotRaconteur as RR
import pytest
import socket
import threading
import time

# Regression test: TcpTransport MaxConnectionCount counted only connections that had already registered (after the
# client's connection message), and checked after the new socket was already being served, so more connections than
# the limit were accepted (with a limit of 2, all of 6 simultaneous connections). Connections over the limit are now
# refused, every accepted socket counts from accept until it closes, and a closed connection frees its slot.

_robdef = """
service experimental.tcp_max_connection_count

object obj
    property int32 p
end
"""


class _obj_impl(object):
    def __init__(self):
        self.p = 0


def _wait_for(pred, timeout=10.0):
    t_end = time.time() + timeout
    while time.time() < t_end:
        if pred():
            return True
        time.sleep(0.02)
    return pred()


class _Server(object):
    def __init__(self, max_count):
        self.node = RR.RobotRaconteurNode()
        self.node.Init()
        self.t = RR.TcpTransport(self.node)
        self.t.MaxConnectionCount = max_count
        self.t.StartServer(0, True)
        self.node.RegisterTransport(self.t)
        self.node.RegisterServiceType(_robdef)
        self.node.RegisterService("svc", "experimental.tcp_max_connection_count.obj", _obj_impl())
        self.port = self.t.GetListenPort()
        self.url = "rr+tcp://127.0.0.1:%d/?service=svc" % self.port


def _client():
    n = RR.RobotRaconteurNode()
    n.Init()
    t = RR.TcpTransport(n)
    t.DefaultConnectTimeout = 5000
    n.RegisterTransport(t)
    return n


def _try_connect(node, url):
    try:
        c = node.ConnectService(url)
        c.p = 1
        return c
    except RR.RobotRaconteurException:
        return None


def test_simultaneous_connections_limited():
    s = _Server(2)
    nodes = []
    try:
        ok = []
        done = []
        lock = threading.Lock()
        for i in range(6):
            n = _client()
            nodes.append(n)

            def h(obj, err, i=i):
                with lock:
                    if err is None:
                        ok.append(i)
                    done.append(i)
            n.AsyncConnectService(s.url, None, None, None, h, 5000)
        assert _wait_for(lambda: len(done) == 6, 15)
        assert len(ok) == 2, ok
    finally:
        for n in nodes:
            n.Shutdown()
        s.node.Shutdown()


def test_idle_sockets_count_and_slots_are_released():
    s = _Server(2)
    nodes = []
    raw = []
    try:
        # Accepted sockets that never send anything hold a slot
        for _ in range(2):
            raw.append(socket.create_connection(("127.0.0.1", s.port)))
        time.sleep(0.2)
        n = _client()
        nodes.append(n)
        assert _try_connect(n, s.url) is None

        # Closing them frees the slots
        for r in raw:
            r.close()
        raw = []
        assert _wait_for(lambda: _try_connect(n, s.url) is not None)

        # One connection is open; a second one fits, a third is refused
        n2 = _client()
        nodes.append(n2)
        c2 = _try_connect(n2, s.url)
        assert c2 is not None
        n3 = _client()
        nodes.append(n3)
        assert _try_connect(n3, s.url) is None

        # Disconnecting a client frees its slot
        n2.DisconnectService(c2)
        assert _wait_for(lambda: _try_connect(n3, s.url) is not None)

        # A socket that fails the handshake (not Robot Raconteur) frees its slot too
        n3.Shutdown()
        nodes.remove(n3)
        bad = socket.create_connection(("127.0.0.1", s.port))
        bad.sendall(b"NOT A ROBOT RACONTEUR CONNECTION\r\n\r\n" * 4)
        bad.settimeout(10)
        try:
            while bad.recv(4096):
                pass
        except (OSError, socket.error):
            pass
        bad.close()
        n4 = _client()
        nodes.append(n4)
        assert _wait_for(lambda: _try_connect(n4, s.url) is not None)
    finally:
        for r in raw:
            r.close()
        for n in nodes:
            n.Shutdown()
        s.node.Shutdown()


def test_unlimited_by_default():
    s = _Server(0)
    nodes = []
    try:
        for _ in range(5):
            n = _client()
            nodes.append(n)
            assert _try_connect(n, s.url) is not None
    finally:
        for n in nodes:
            n.Shutdown()
        s.node.Shutdown()
