import socket

import pytest
import RobotRaconteur as RR

# Regression test: when TcpTransport.StartServer failed on a later listen endpoint (here IPv6 loopback, port in
# use), the endpoints that had already started kept accepting connections, and StartServer could not be called
# again because the server counted as started.


def test_tcp_start_server_failure_closes_started_endpoints():
    try:
        blocker = socket.socket(socket.AF_INET6, socket.SOCK_STREAM)
        blocker.setsockopt(socket.IPPROTO_IPV6, socket.IPV6_V6ONLY, 1)
        blocker.bind(("::1", 0))
        blocker.listen(1)
    except (OSError, AttributeError):
        pytest.skip("IPv6 loopback not available")
    port = blocker.getsockname()[1]

    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        t = RR.TcpTransport(node)
        node.RegisterTransport(t)
        with pytest.raises(Exception):
            t.StartServer(port, True)

        # The IPv4 loopback endpoint must not be left listening
        probe = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        probe.settimeout(5)
        try:
            assert probe.connect_ex(("127.0.0.1", port)) != 0
        finally:
            probe.close()

        # The server can be started once the port is free
        blocker.close()
        t.StartServer(port, True)
        assert t.GetListenPort() == port
    finally:
        blocker.close()
        node.Shutdown()
