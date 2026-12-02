import os
import pytest
import subprocess
import sys
import textwrap

# Regression test: when the transport was closed while a TCP client connect was attaching the new socket,
# ASIOStreamBaseTransport::AsyncAttachStream invoked the connect handler synchronously from its catch block.
# TcpConnector::connected_callback holds this_lock while attaching and the handler (connected_callback2 ->
# handle_error) locks it again, so the connecting thread deadlocked and RobotRaconteurNode::Shutdown hung waiting
# for the same lock. Repeatedly shutting down a node with connects in flight to a server that closes every
# connection hit it within a few iterations. Runs in a subprocess so a hang fails the test instead of the suite.

_script = textwrap.dedent("""
    import RobotRaconteur as RR
    import socket
    import sys
    import threading
    import time

    ls = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    ls.bind(("127.0.0.1", 0))
    ls.listen(64)
    port = ls.getsockname()[1]

    def server():
        while True:
            try:
                c, _ = ls.accept()
                c.close()
            except OSError:
                return

    th = threading.Thread(target=server)
    th.daemon = True
    th.start()

    for i in range(int(sys.argv[1])):
        n = RR.RobotRaconteurNode()
        n.Init()
        t = RR.TcpTransport(n)
        n.RegisterTransport(t)
        for k in range(4):
            n.AsyncConnectService("rr+tcp://127.0.0.1:%d/?service=svc" % port, None, None, None,
                                  lambda o, e: None, 5000)
        time.sleep((i % 7) * 0.0005)
        n.Shutdown()
    print("DONE")
""")


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run with a timeout (Python 3)")
def test_shutdown_while_tcp_connect_attaching():
    try:
        p = subprocess.run([sys.executable, "-c", _script, "150"], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=120, env=dict(os.environ))
    except subprocess.TimeoutExpired:
        raise AssertionError("RobotRaconteurNode.Shutdown hung with TCP connects in flight")
    out = p.stdout.decode("utf-8", errors="replace")
    assert p.returncode == 0 and "DONE" in out, out
