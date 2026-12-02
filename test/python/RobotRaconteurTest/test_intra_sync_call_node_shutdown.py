import subprocess
import sys

import pytest

# Regression test: a synchronous call over IntraTransport waited for a send completion posted to the thread pool.
# When the node was shut down from another thread during the call, the completion was never run and the calling
# thread blocked forever. The scenario runs in a child process so that a hang fails the test.

_script = r'''
import sys
import threading
import time
import RobotRaconteur as RR

robdef = """
service experimental.intra_sync_call_node_shutdown

object testobj
    property double d1
end
"""


class testobj_impl(object):
    def __init__(self):
        self.d1 = 0.0


server = RR.RobotRaconteurNode()
server.Init()
server.SetNodeName("intra_sync_call_node_shutdown_server")
t1 = RR.IntraTransport(server)
server.RegisterTransport(t1)
t1.StartServer()
server.RegisterServiceType(robdef)
server.RegisterService("service1", "experimental.intra_sync_call_node_shutdown.testobj", testobj_impl())

for i in range(25):
    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    c = client.ConnectService("rr+intra:///?nodename=intra_sync_call_node_shutdown_server&service=service1")
    returned = threading.Event()

    def worker():
        try:
            while True:
                c.d1
        except Exception:
            pass
        returned.set()

    t = threading.Thread(target=worker)
    t.daemon = True
    t.start()
    time.sleep(0.02)
    client.Shutdown()
    assert returned.wait(20), "call did not return after node shutdown (iteration %d)" % i

print("SHUTDOWN_OK")
sys.stdout.flush()
# Skip interpreter teardown with the nodes still running
import os
os._exit(0)
'''


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run (Python 3.5+)")
def test_intra_sync_call_node_shutdown():
    p = subprocess.run([sys.executable, "-c", _script], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=240)
    out = p.stdout.decode(errors="replace")
    assert p.returncode == 0 and "SHUTDOWN_OK" in out, out
