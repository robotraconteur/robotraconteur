import RobotRaconteur as RR
import pytest
import socket

from surface_util import start_tcp_server

# WebSocket origin checks on the TCP server: the accept branches of the origin matcher (exact after normalization,
# "scheme://" prefix, "*." wildcard), and origin validation in AddWebSocketAllowedOrigin.

_robdef = """
service experimental.surface_limits

object obj
    property int32 p
end
"""


class _obj_impl(object):
    def __init__(self):
        self.p = 0


def _ws_handshake_status(port, origin):
    s = socket.create_connection(("127.0.0.1", port), timeout=5)
    try:
        req = ("GET / HTTP/1.1\r\n"
               "Host: 127.0.0.1:%d\r\n"
               "Upgrade: websocket\r\n"
               "Connection: Upgrade\r\n"
               "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
               "Sec-WebSocket-Version: 13\r\n"
               "Sec-WebSocket-Protocol: robotraconteur.robotraconteur.com\r\n"
               "Origin: %s\r\n\r\n") % (port, origin)
        s.sendall(req.encode("ascii"))
        resp = b""
        while b"\r\n" not in resp:
            d = s.recv(4096)
            if not d:
                break
            resp += d
        return resp.split(b"\r\n")[0].decode("ascii", errors="replace")
    finally:
        s.close()


@pytest.fixture
def ws_server():
    server, st, port, _ = start_tcp_server(_robdef, "limits", _obj_impl(), "experimental.surface_limits.obj")
    try:
        yield st, port
    finally:
        server.Shutdown()


_default_accepted = [
    "https://robotraconteur.com/some/page.html",   # exact match after dropping the path
    "https://robotraconteur.com:443",
    "https://www.robotraconteur.com",              # "*." wildcard
    "https://a.b.robotraconteur.com/x",
    "https://www.robotraconteur.com:443",
    "file://",
    "file:///home/user/page.html",                 # "file://" is a scheme prefix entry
]

_default_rejected = [
    "https://evilrobotraconteur.com",
    "https://robotraconteur.com.evil.example",
    "https://robotraconteur.com:8443",
    "https://www.robotraconteur.com:8443",
    "http://robotraconteur.com",
    "http://www.robotraconteur.com",
    "https-x://www.robotraconteur.com",
    "robotraconteur.com",
    "https:/robotraconteur.com",
    "",
]


@pytest.mark.parametrize("origin", _default_accepted)
def test_ws_default_origin_accepted(ws_server, origin):
    _, port = ws_server
    assert " 101 " in _ws_handshake_status(port, origin), origin


@pytest.mark.parametrize("origin", _default_rejected)
def test_ws_default_origin_rejected(ws_server, origin):
    _, port = ws_server
    assert " 403 " in _ws_handshake_status(port, origin), origin


def test_ws_added_origins(ws_server):
    st, port = ws_server
    st.AddWebSocketAllowedOrigin("https://example.com")
    st.AddWebSocketAllowedOrigin("http://*.example.org:8080")
    st.AddWebSocketAllowedOrigin("http://[::1]:9000")
    st.AddWebSocketAllowedOrigin("https://*")

    origins = st.GetWebSocketAllowedOrigins()
    # Without a port, the default port variant is added as well
    assert "https://example.com" in origins
    assert "https://example.com:443" in origins

    assert " 101 " in _ws_handshake_status(port, "https://example.com")
    assert " 101 " in _ws_handshake_status(port, "https://example.com:443/path")
    assert " 101 " in _ws_handshake_status(port, "http://a.example.org:8080")
    assert " 403 " in _ws_handshake_status(port, "http://a.example.org")
    assert " 403 " in _ws_handshake_status(port, "http://a.example.org:8081")
    assert " 101 " in _ws_handshake_status(port, "http://[::1]:9000")
    # "https://*" allows any https origin
    assert " 101 " in _ws_handshake_status(port, "https://anything.example.net")
    assert " 403 " in _ws_handshake_status(port, "http://anything.example.net")

    st.RemoveWebSocketAllowedOrigin("https://*")
    assert " 403 " in _ws_handshake_status(port, "https://anything.example.net")

    # A bare "scheme://" entry is a scheme prefix, like the default "file://"
    st.AddWebSocketAllowedOrigin("https://")
    assert " 101 " in _ws_handshake_status(port, "https://anything.example.net")
    st.RemoveWebSocketAllowedOrigin("https://")
    assert " 403 " in _ws_handshake_status(port, "https://anything.example.net")


@pytest.mark.parametrize("origin", [
    "example.com",
    "https://exa*mple.com",
    "https://**.example.com",
    "https://*example.com",
    "https://*.ex*ample.com",
    "https://example.com:port",
    "https://example.com:",
    "https://:443",
])
def test_ws_add_invalid_origin(ws_server, origin):
    st, _ = ws_server
    before = list(st.GetWebSocketAllowedOrigins())
    with pytest.raises(RR.InvalidArgumentException):
        st.AddWebSocketAllowedOrigin(origin)
    assert list(st.GetWebSocketAllowedOrigins()) == before
