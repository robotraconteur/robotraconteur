import subprocess
import sys
import textwrap

import pytest

# A subscription filter with a Python predicate: Discovery calls the predicate from a pool thread while it holds its
# node cache locks, and the predicate needs the GIL. Creating a subscription takes the same locks, so it must not hold
# the GIL while it waits for them. A hang takes the whole interpreter, so the scenario runs in a child process with a
# timeout.

_script = textwrap.dedent('''
    import sys
    import time
    import RobotRaconteur as RR

    _robdef = """
    service experimental.subscription_filter_predicate_gil

    object testobj
        property double d1
    end
    """

    _type = "experimental.subscription_filter_predicate_gil.testobj"


    class _testobj_impl(object):
        def __init__(self):
            self.d1 = 1.0


    calls = [0]


    def _predicate(info):
        calls[0] += 1
        return sum(range(100)) > 0


    # A longer switch interval widens the window in which a pool thread waits for the GIL in the predicate
    sys.setswitchinterval(0.05)

    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("subscription_filter_predicate_gil_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    server.RegisterService("service1", _type, _testobj_impl())

    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    t2.StartClient()
    try:
        f = RR.ServiceSubscriptionFilter()
        f.Predicate = _predicate
        sub = client.SubscribeServiceByType([_type], f)
        for _ in range(500):
            if calls[0] > 0:
                break
            time.sleep(0.01)
        assert calls[0] > 0
        print("running", flush=True)

        t_end = time.time() + 10.0
        i = 0
        while time.time() < t_end:
            # Each change of the server's services makes the client update its service info and call the predicate
            name = "extra%d" % (i % 4)
            if i % 8 < 4:
                server.RegisterService(name, _type, _testobj_impl())
            else:
                server.CloseService(name)
            for _ in range(5):
                s = client.SubscribeServiceByType([_type], f)
                s.Close()
            i += 1
        sub.Close()
    finally:
        client.Shutdown()
        server.Shutdown()
    print("done", calls[0])
''')


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run with a timeout (Python 3.5)")
def test_subscription_filter_predicate_gil():
    try:
        p = subprocess.run([sys.executable, "-X", "faulthandler", "-c", _script], stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, universal_newlines=True, timeout=90)
    except subprocess.TimeoutExpired as e:
        assert False, "SubscribeServiceByType deadlocked with a Python filter predicate, output: %r" % (e.stdout,)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "done" in p.stdout
