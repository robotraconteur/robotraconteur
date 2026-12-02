import RobotRaconteur as RR
import os
import pytest
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import textwrap
import threading

from surface_util import start_tcp_server

# The secure WebSocket client (TcpWSSWebSocketConnector, rr+wss://) without network access: a local TLS terminator
# with a certificate from a throwaway test CA forwards to the plain WebSocket port of a local node. The wss client
# trusts OpenSSL's default verify paths (not the Robot Raconteur node roots), so the client runs in a subprocess with
# OpenSSL's SSL_CERT_FILE set to the test CA (OpenSSL backend only).

pytestmark = pytest.mark.skipif(sys.platform == "win32" or shutil.which("openssl") is None,
                                reason="needs the OpenSSL backend and the openssl command line tool")

_robdef = """
service experimental.surface_wss

object obj
    property int32 p
end
"""


class _obj_impl(object):
    def __init__(self):
        self.p = 42


def _openssl(*args, **kw):
    subprocess.run(["openssl"] + list(args), check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                   **kw)


def _make_certs(d):
    ca_key = os.path.join(d, "ca.key")
    ca_crt = os.path.join(d, "ca.pem")
    srv_key = os.path.join(d, "srv.key")
    srv_csr = os.path.join(d, "srv.csr")
    srv_crt = os.path.join(d, "srv.pem")
    ext = os.path.join(d, "srv.ext")
    _openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", ca_key, "-out", ca_crt, "-days", "2",
             "-subj", "/CN=RR surface test CA", "-addext", "basicConstraints=critical,CA:TRUE",
             "-addext", "keyUsage=critical,keyCertSign,cRLSign")
    _openssl("req", "-newkey", "rsa:2048", "-nodes", "-keyout", srv_key, "-out", srv_csr, "-subj", "/CN=localhost")
    with open(ext, "w") as f:
        f.write("subjectAltName=DNS:localhost\nextendedKeyUsage=serverAuth\nbasicConstraints=CA:FALSE\n")
    _openssl("x509", "-req", "-in", srv_csr, "-CA", ca_crt, "-CAkey", ca_key, "-CAcreateserial", "-out", srv_crt,
             "-days", "2", "-extfile", ext)
    return ca_crt, srv_crt, srv_key


class _TlsTerminator(object):
    """Accepts TLS on a loopback port and forwards the decrypted stream to target_port.

    mode "forward" relays the stream, mode "close" closes each connection right after the TLS handshake.
    """

    def __init__(self, target_port, certfile, keyfile, mode="forward"):
        self.ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.ctx.load_cert_chain(certfile, keyfile)
        self.target_port = target_port
        self.mode = mode
        self.listen = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.listen.bind(("127.0.0.1", 0))
        self.listen.listen(8)
        self.port = self.listen.getsockname()[1]
        self.stop = threading.Event()
        self.socks = []
        th = threading.Thread(target=self._accept)
        th.daemon = True
        th.start()

    def _accept(self):
        self.listen.settimeout(0.1)
        while not self.stop.is_set():
            try:
                c, _ = self.listen.accept()
            except socket.timeout:
                continue
            except OSError:
                return
            th = threading.Thread(target=self._handle, args=(c,))
            th.daemon = True
            th.start()

    def _handle(self, c):
        try:
            c.settimeout(10)
            t = self.ctx.wrap_socket(c, server_side=True)
        except (OSError, ssl.SSLError):
            c.close()
            return
        self.socks.append(t)
        if self.mode == "close":
            t.close()
            return
        s = socket.create_connection(("127.0.0.1", self.target_port))
        self.socks.append(s)

        def pump(a, b):
            try:
                while True:
                    d = a.recv(65536)
                    if not d:
                        break
                    b.sendall(d)
            except (OSError, ssl.SSLError):
                pass
            for x in (a, b):
                try:
                    x.close()
                except OSError:
                    pass
        t.settimeout(None)
        th = threading.Thread(target=pump, args=(s, t))
        th.daemon = True
        th.start()
        pump(t, s)

    def close(self):
        self.stop.set()
        self.listen.close()
        for s in self.socks:
            try:
                s.close()
            except OSError:
                pass


_client_script = textwrap.dedent("""
    import RobotRaconteur as RR, os, sys
    node = RR.RobotRaconteurNode()
    node.Init()
    if os.environ.get("RR_SURFACE_DEBUG"):
        node.SetLogLevel(RR.LogLevel_Debug)
    try:
        t = RR.TcpTransport(node)
        t.DefaultConnectTimeout = 10000
        node.RegisterTransport(t)
        try:
            c = node.ConnectService(sys.argv[1])
            print("RESULT connected %d" % c.p)
        except Exception as e:
            print("RESULT failed %s %s" % (type(e).__name__, e))
    finally:
        node.Shutdown()
""")


def _run_client(url, ca_file):
    env = dict(os.environ)
    env.pop("SSL_CERT_FILE", None)
    env.pop("SSL_CERT_DIR", None)
    if ca_file is not None:
        env["SSL_CERT_FILE"] = ca_file
    else:
        # An empty trust store, so the system CAs cannot vouch for the test certificate either
        env["SSL_CERT_FILE"] = os.devnull
        env["SSL_CERT_DIR"] = os.devnull
    p = subprocess.run([sys.executable, "-c", _client_script, url], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=60)
    out = p.stdout.decode("utf-8", errors="replace")
    lines = [l for l in out.splitlines() if l.startswith("RESULT ")]
    assert lines, out
    if os.environ.get("RR_SURFACE_DEBUG"):
        sys.stderr.write(out)
    return lines[-1]


@pytest.fixture(scope="module")
def wss_setup():
    d = tempfile.mkdtemp(prefix="rr_surface_wss_")
    ca, crt, key = _make_certs(d)
    server, _, port, _ = start_tcp_server(_robdef, "wss", _obj_impl(), "experimental.surface_wss.obj")
    try:
        yield server, port, ca, crt, key
    finally:
        server.Shutdown()


def test_wss_connect_with_trusted_ca(wss_setup):
    server, port, ca, crt, key = wss_setup
    term = _TlsTerminator(port, crt, key)
    try:
        r = _run_client("rr+wss://localhost:%d/?service=wss" % term.port, ca)
        assert r == "RESULT connected 42", r
    finally:
        term.close()


def test_wss_untrusted_or_wrong_host_is_refused(wss_setup):
    server, port, ca, crt, key = wss_setup
    term = _TlsTerminator(port, crt, key)
    try:
        # The test CA is not trusted
        r = _run_client("rr+wss://localhost:%d/?service=wss" % term.port, None)
        assert r.startswith("RESULT failed"), r
        # The certificate is for "localhost", not 127.0.0.1
        r = _run_client("rr+wss://127.0.0.1:%d/?service=wss" % term.port, ca)
        assert r.startswith("RESULT failed"), r
    finally:
        term.close()


def test_wss_server_closes_after_handshake(wss_setup):
    server, port, ca, crt, key = wss_setup
    term = _TlsTerminator(port, crt, key, mode="close")
    try:
        r = _run_client("rr+wss://localhost:%d/?service=wss" % term.port, ca)
        assert r.startswith("RESULT failed"), r
    finally:
        term.close()
