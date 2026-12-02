import RobotRaconteur as RR
import os
import socket
import threading
import time


def start_tcp_server(robdef, service_name, obj, obj_type, node_id=None, node_name=None, configure=None,
                     security=None):
    """Start a node with a TCP server on a loopback port and register a single service.

    configure(transport) is called before the server starts. Returns (node, transport, port, server_context).
    """
    node = RR.RobotRaconteurNode()
    if node_id is not None:
        node.SetNodeID(RR.NodeID(node_id))
    if node_name is not None:
        node.SetNodeName(node_name)
    node.Init()
    if os.environ.get("RR_SURFACE_DEBUG"):
        node.SetLogLevel(RR.LogLevel_Debug)
    try:
        t = RR.TcpTransport(node)
        if configure is not None:
            configure(t)
        t.StartServer(0, True)
        node.RegisterTransport(t)
        node.RegisterServiceType(robdef)
        ctx = node.RegisterService(service_name, obj_type, obj, security)
        return node, t, t.GetListenPort(), ctx
    except Exception:
        node.Shutdown()
        raise


def start_tcp_client(configure=None):
    """Start a node with a client TCP transport. configure(transport) is called before registering it."""
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        t = RR.TcpTransport(node)
        if configure is not None:
            configure(t)
        node.RegisterTransport(t)
        return node, t
    except Exception:
        node.Shutdown()
        raise


def tcp_url(port, service_name, node_id=None):
    url = "rr+tcp://127.0.0.1:%d/?service=%s" % (port, service_name)
    if node_id is not None:
        url += "&nodeid=" + node_id
    return url


def wait_for(pred, timeout=10.0, interval=0.01):
    t_end = time.time() + timeout
    while time.time() < t_end:
        if pred():
            return True
        time.sleep(interval)
    return pred()


class TcpProxy(object):
    """Loopback TCP proxy between a client and a server that changes how the byte stream is chunked.

    mode "coalesce": buffer each direction for `delay` seconds and forward it with a single sendall, so
    several messages (and partial messages) reach the receiver in one read.
    mode "split": forward in chunks of `chunk` bytes with a short pause, so every message arrives in many reads.
    mode "pass": forward as received.
    """

    def __init__(self, target_port, mode="pass", delay=0.02, chunk=3):
        self.target_port = target_port
        self.mode = mode
        self.delay = delay
        self.chunk = chunk
        self._listen = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self._listen.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._listen.bind(("127.0.0.1", 0))
        self._listen.listen(16)
        self.port = self._listen.getsockname()[1]
        self._stop = threading.Event()
        self._socks = []
        self._lock = threading.Lock()
        self.bytes_forwarded = 0
        self._threads = [threading.Thread(target=self._accept_loop)]
        self._threads[0].daemon = True
        self._threads[0].start()

    def _accept_loop(self):
        self._listen.settimeout(0.1)
        while not self._stop.is_set():
            try:
                c, _ = self._listen.accept()
            except socket.timeout:
                continue
            except OSError:
                return
            try:
                s = socket.create_connection(("127.0.0.1", self.target_port))
            except OSError:
                c.close()
                continue
            for x in (c, s):
                x.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            with self._lock:
                self._socks.extend([c, s])
            for a, b in ((c, s), (s, c)):
                th = threading.Thread(target=self._pump, args=(a, b))
                th.daemon = True
                th.start()
                self._threads.append(th)

    def _pump(self, src, dst):
        src.settimeout(0.05)
        buf = b""
        last = time.time()
        try:
            while not self._stop.is_set():
                try:
                    d = src.recv(65536)
                    if not d:
                        break
                    buf += d
                except socket.timeout:
                    pass
                if not buf:
                    continue
                if self.mode == "coalesce":
                    if time.time() - last < self.delay:
                        continue
                    dst.sendall(buf)
                elif self.mode == "split":
                    for i in range(0, len(buf), self.chunk):
                        dst.sendall(buf[i:i + self.chunk])
                        if i % (self.chunk * 64) == 0:
                            time.sleep(0.0005)
                else:
                    dst.sendall(buf)
                with self._lock:
                    self.bytes_forwarded += len(buf)
                buf = b""
                last = time.time()
            if buf:
                dst.sendall(buf)
        except OSError:
            pass
        finally:
            for x in (src, dst):
                try:
                    x.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass

    def close(self):
        self._stop.set()
        try:
            self._listen.close()
        except OSError:
            pass
        with self._lock:
            for s in self._socks:
                try:
                    s.close()
                except OSError:
                    pass
        for th in self._threads:
            th.join(2)
