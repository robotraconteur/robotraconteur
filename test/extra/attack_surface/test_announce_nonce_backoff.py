import RobotRaconteur as RR
import pytest
import socket
import threading
import time
import uuid

from surface_util import TcpProxy

# Announces are not authenticated. A peer that announces a real node with a new ServiceStateNonce in every packet
# must not make a subscribed client re-query that node at the fastest retry rate for as long as it keeps sending:
# the service info update backoff has to keep growing. The announced URL points at a proxy in front of the real node
# that counts the connections the client opens.

_ANNOUNCE_PORT = 48653

_robdef = """
service experimental.surface_announce_nonce

object obj
    property int32 p
end
"""


class _obj(object):
    def __init__(self):
        self.p = 1


class _CountingProxy(TcpProxy):
    def __init__(self, port):
        self.accepted = 0
        TcpProxy.__init__(self, port)

    def _accept_loop(self):
        self._listen.settimeout(0.1)
        while not self._stop.is_set():
            try:
                c, _ = self._listen.accept()
            except socket.timeout:
                continue
            except OSError:
                return
            with self._lock:
                self.accepted += 1
            try:
                s = socket.create_connection(("127.0.0.1", self.target_port))
            except OSError:
                c.close()
                continue
            with self._lock:
                self._socks.extend([c, s])
            for a, b in ((c, s), (s, c)):
                th = threading.Thread(target=self._pump, args=(a, b))
                th.daemon = True
                th.start()
                self._threads.append(th)


def test_new_nonce_in_every_announce_does_not_reset_backoff():
    server = RR.RobotRaconteurNode()
    server.Init()
    client = None
    proxy = None
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        ts = RR.TcpTransport(server)
        server.RegisterTransport(ts)
        ts.StartServer(0, True)
        server.RegisterServiceType(_robdef)
        server.RegisterService("svc", "experimental.surface_announce_nonce.obj", _obj())
        server_id = str(server.NodeID).strip("{}")
        proxy = _CountingProxy(ts.GetListenPort())

        client = RR.RobotRaconteurNode()
        client.Init()
        tc = RR.TcpTransport(client)
        client.RegisterTransport(tc)
        try:
            tc.EnableNodeDiscoveryListening(RR.IPNodeDiscoveryFlags_NODE_LOCAL | RR.IPNodeDiscoveryFlags_LINK_LOCAL)
        except Exception as e:
            pytest.skip("discovery port not available: %s" % e)
        client.RegisterServiceType(_robdef)
        sub = client.SubscribeServiceByType(["experimental.surface_announce_nonce.obj"])

        url = "rr+tcp://127.0.0.1:%d/?nodeid=%s&service=RobotRaconteurServiceIndex" % (proxy.port, server_id)

        def announce(nonce):
            pkt = "Robot Raconteur Node Discovery Packet\n{%s}\n%s\nServiceStateNonce: %s\n" % (server_id, url, nonce)
            u.sendto(pkt.encode("utf-8"), ("127.0.0.1", _ANNOUNCE_PORT))

        # The subscription finds the node through the announced URL and connects
        t_end = time.time() + 15
        while time.time() < t_end and len(sub.GetConnectedClients()) == 0:
            announce("surfacenonce1")
            time.sleep(0.2)
        assert len(sub.GetConnectedClients()) == 1

        # Then a new nonce in every announce for 20 s
        with proxy._lock:
            accepted_before = proxy.accepted
        t_end = time.time() + 20
        while time.time() < t_end:
            announce(uuid.uuid4().hex[:16])
            time.sleep(0.2)
        with proxy._lock:
            accepted = proxy.accepted - accepted_before

        # About 5-9 with a growing backoff; about 29 (1.5 per second) when every new nonce restarts it
        assert accepted < 18, accepted
        # The client stays connected
        assert len(sub.GetConnectedClients()) == 1
        sub.Close()
    finally:
        u.close()
        if client is not None:
            client.Shutdown()
        server.Shutdown()
        if proxy is not None:
            proxy.close()
