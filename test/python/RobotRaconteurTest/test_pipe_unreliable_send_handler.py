import subprocess
import sys

import pytest

# Regression test: sends on an unreliable pipe replaced the caller's completion handler with an empty one, so
# AsyncSendPacket handlers were never called and the synchronous SendPacket blocked forever. The scenario runs in a
# child process so that a hang fails the test instead of blocking it.

_script = r'''
import sys
import threading
import time
import RobotRaconteur as RR

robdef = """
service experimental.pipe_unreliable_send_handler

object testobj
    pipe double p1 [unreliable]
end
"""


class testobj_impl(object):
    def __init__(self):
        self.server_eps = []

    def RRServiceObjectInit(self, ctx, service_path):
        self.p1.PipeConnectCallback = self.server_eps.append


server = RR.RobotRaconteurNode()
server.Init()
server.SetNodeName("pipe_unreliable_send_handler_server")
t1 = RR.IntraTransport(server)
server.RegisterTransport(t1)
t1.StartServer()
server.RegisterServiceType(robdef)
obj = testobj_impl()
server.RegisterService("service1", "experimental.pipe_unreliable_send_handler.testobj", obj)

client = RR.RobotRaconteurNode()
client.Init()
t2 = RR.IntraTransport(client)
client.RegisterTransport(t2)
c = client.ConnectService("rr+intra:///?nodename=pipe_unreliable_send_handler_server&service=service1")
ep = c.p1.Connect(-1)
assert ep.IsUnreliable
for _ in range(500):
    if len(obj.server_eps) > 0:
        break
    time.sleep(0.01)
assert len(obj.server_eps) == 1

client_sent = threading.Event()
ep.AsyncSendPacket(1.0, lambda packet_number, err: client_sent.set())
assert client_sent.wait(5), "client AsyncSendPacket handler was not called"

server_sent = threading.Event()
obj.server_eps[0].AsyncSendPacket(2.0, lambda packet_number, err: server_sent.set())
assert server_sent.wait(5), "service AsyncSendPacket handler was not called"

# The synchronous send returns
ep.SendPacket(3.0)
obj.server_eps[0].SendPacket(4.0)
print("SEND_OK")
sys.stdout.flush()
# Skip interpreter teardown with the nodes still running
import os
os._exit(0)
'''


@pytest.mark.skipif(sys.version_info < (3, 5), reason="needs subprocess.run (Python 3.5+)")
def test_pipe_unreliable_send_handler():
    p = subprocess.run([sys.executable, "-c", _script], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    out = p.stdout.decode(errors="replace")
    assert p.returncode == 0 and "SEND_OK" in out, out
