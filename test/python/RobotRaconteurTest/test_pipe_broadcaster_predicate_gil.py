import subprocess
import sys
import textwrap

import pytest

# A PipeBroadcaster with a Python predicate: SendPacket holds the broadcaster's endpoint lock while it calls the
# predicate, which needs the GIL. The other broadcaster calls take the same lock, so they must not hold the GIL while
# they wait for it. A hang takes the whole interpreter, so the scenario runs in a child process with a timeout.

_script = textwrap.dedent('''
    import threading
    import time
    import RobotRaconteur as RR

    _robdef = """
    service experimental.pipe_broadcaster_predicate_gil

    object testobj
        pipe double p1 [readonly]
    end
    """


    class _testobj_impl(object):
        pass


    def _predicate(ep, index):
        # Some Python work so the GIL is wanted while the endpoint lock is held
        return sum(range(100)) > 0


    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("pipe_broadcaster_predicate_gil_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    obj = _testobj_impl()
    server.RegisterService("service1", "experimental.pipe_broadcaster_predicate_gil.testobj", obj)
    obj.p1.SetPredicate(_predicate)

    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    try:
        c = client.ConnectService("rr+intra:///?nodename=pipe_broadcaster_predicate_gil_server&service=service1")
        ep = c.p1.Connect(-1)
        for _ in range(500):
            if obj.p1.ActivePipeEndpointCount > 0:
                break
            time.sleep(0.01)
        assert obj.p1.ActivePipeEndpointCount == 1

        stop = [False]

        def _send():
            while not stop[0]:
                obj.p1.SendPacket(1.0)

        th = threading.Thread(target=_send)
        th.start()
        print("running", flush=True)
        t_end = time.time() + 2.0
        while time.time() < t_end:
            obj.p1.ActivePipeEndpointCount
            obj.p1.MaxBacklog
        stop[0] = True
        th.join()
        ep.Close()
    finally:
        client.Shutdown()
        server.Shutdown()
    print("done")
''')


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run with a timeout (Python 3.5)")
def test_pipe_broadcaster_predicate_gil():
    try:
        p = subprocess.run([sys.executable, "-X", "faulthandler", "-c", _script], stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, universal_newlines=True, timeout=60)
    except subprocess.TimeoutExpired as e:
        assert False, "PipeBroadcaster calls deadlocked with a Python predicate, output: %r" % (e.stdout,)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "done" in p.stdout
