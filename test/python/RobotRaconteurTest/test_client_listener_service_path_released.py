import subprocess
import sys

import pytest

# Regression test: ClientContext called the ServicePathReleased client listener (and closed the released stubs)
# while holding its stubs lock, so a listener that looked up an objref deadlocked the client. The scenario runs in
# a child process so that a hang fails the test instead of blocking it.

_script = r'''
import sys
import threading
import RobotRaconteur as RR

robdef = """
service experimental.client_listener_path_released

object root
    objref sub o2
    function void replace_o2()
end

object sub
    property double d1
end
"""


class sub_impl(object):
    def __init__(self):
        self.d1 = 0.0


class root_impl(object):
    def __init__(self):
        self._o2 = sub_impl()

    def get_o2(self):
        return self._o2, "experimental.client_listener_path_released.sub"

    def replace_o2(self):
        # Replace the object before releasing its path: the client's listener asks for o2 again as soon as the
        # release notice arrives, which can be before this method returns
        self._o2 = sub_impl()
        RR.ServerContext.GetCurrentServerContext().ReleaseServicePath(
            RR.ServerContext.GetCurrentServicePath() + ".o2")


server = RR.RobotRaconteurNode()
server.Init()
server.SetNodeName("client_listener_path_released_server")
t1 = RR.IntraTransport(server)
server.RegisterTransport(t1)
t1.StartServer()
server.RegisterServiceType(robdef)
server.RegisterService("service1", "experimental.client_listener_path_released.root", root_impl())

client = RR.RobotRaconteurNode()
client.Init()
t2 = RR.IntraTransport(client)
client.RegisterTransport(t2)

holder = {}
listener_done = threading.Event()


def listener(c, evt, param):
    if evt == RR.ClientServiceListenerEventType_ServicePathReleased:
        # Look up the replaced object from the listener
        holder["d1"] = holder["c"].get_o2().d1
        listener_done.set()


c = client.ConnectService("rr+intra:///?nodename=client_listener_path_released_server&service=service1", None, None,
                          listener)
holder["c"] = c
c.get_o2().d1 = 1.0
c.replace_o2()
assert listener_done.wait(10), "ServicePathReleased listener did not return"
assert holder["d1"] == 0.0
assert c.get_o2().d1 == 0.0
print("LISTENER_OK")
sys.stdout.flush()
# Skip interpreter teardown with the nodes still running
import os
os._exit(0)
'''


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run (Python 3.5+)")
def test_client_listener_service_path_released():
    p = subprocess.run([sys.executable, "-c", _script], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    out = p.stdout.decode(errors="replace")
    assert p.returncode == 0 and "LISTENER_OK" in out, out
