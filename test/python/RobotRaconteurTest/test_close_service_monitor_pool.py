import subprocess
import sys
import textwrap

import pytest

# Closing a service from Python after a client used a monitor lock on it. ServerContext::Close shuts down the
# service's monitor thread pool and joins its threads; Python thread pool threads take the GIL when they exit, so
# CloseService must not hold the GIL while it runs. A hang takes the whole interpreter, so the scenario runs in a
# child process with a timeout.

_script = textwrap.dedent('''
    import RobotRaconteur as RR

    _robdef = """
    service experimental.close_service_monitor_pool

    object testobj
        property double d1
    end
    """


    class _testobj_impl(object):
        def __init__(self):
            self.d1 = 1.0

        def RobotRaconteurMonitorEnter(self, timeout):
            pass

        def RobotRaconteurMonitorExit(self):
            pass


    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("close_service_monitor_pool_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    server.RegisterService("service1", "experimental.close_service_monitor_pool.testobj", _testobj_impl())

    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    try:
        c = client.ConnectService("rr+intra:///?nodename=close_service_monitor_pool_server&service=service1")
        with client.ScopedMonitorLock(c):
            assert c.d1 == 1.0
        print("closing", flush=True)
        server.CloseService("service1")
    finally:
        client.Shutdown()
        server.Shutdown()
    print("done")
''')


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run with a timeout (Python 3.5)")
def test_close_service_after_monitor_lock():
    try:
        p = subprocess.run([sys.executable, "-X", "faulthandler", "-c", _script], stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, universal_newlines=True, timeout=60)
    except subprocess.TimeoutExpired as e:
        assert False, "CloseService hung after a monitor lock, output: %r" % (e.stdout,)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "done" in p.stdout
