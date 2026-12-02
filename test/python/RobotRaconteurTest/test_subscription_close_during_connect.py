import RobotRaconteur as RR
import time
import threading

# Regression test: closing a subscription while its connect was still in flight left the client connected: the
# connect completed afterwards and nothing disconnected it.

_robdef = """
service experimental.subscription_close_during_connect

object testobj
    property double d1
end
"""


class _testobj_impl(object):
    def __init__(self):
        self.d1 = 0.0


def test_subscription_close_during_connect():
    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("subscription_close_during_connect_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    ctx = server.RegisterService("service1", "experimental.subscription_close_during_connect.testobj",
                                 _testobj_impl())
    count = {"connected": 0, "disconnected": 0}
    count_lock = threading.Lock()

    def listener(context, evt, param):
        with count_lock:
            if evt == RR.ServerServiceListenerEventType_ClientConnected:
                count["connected"] += 1
            if evt == RR.ServerServiceListenerEventType_ClientDisconnected:
                count["disconnected"] += 1

    ctx.AddServerServiceListener(listener)

    client = RR.RobotRaconteurNode()
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    try:
        for _ in range(5):
            sub = client.SubscribeService(
                "rr+intra:///?nodename=subscription_close_during_connect_server&service=service1")
            sub.Close()

        # Every client that connected after the close is disconnected again
        time.sleep(1)
        for _ in range(100):
            if count["connected"] == count["disconnected"]:
                break
            time.sleep(0.1)
        assert count["connected"] == count["disconnected"]
    finally:
        client.Shutdown()
        server.Shutdown()
