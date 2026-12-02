import RobotRaconteur as RR
import time

# Regression test: a URL subscription whose first connect attempt threw (no transport registered yet for the URL
# scheme) dropped its client record, so the retry timer had nothing to retry and the subscription never connected.

_robdef = """
service experimental.subscription_url_before_transport

object testobj
    property double d1
end
"""


class _testobj_impl(object):
    def __init__(self):
        self.d1 = 1.5


def test_subscription_url_before_transport():
    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName("subscription_url_before_transport_server")
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    server.RegisterService("service1", "experimental.subscription_url_before_transport.testobj", _testobj_impl())

    client = RR.RobotRaconteurNode()
    client.Init()
    try:
        # No transport can handle the URL yet
        sub = client.SubscribeService(
            "rr+intra:///?nodename=subscription_url_before_transport_server&service=service1")
        time.sleep(0.5)
        t2 = RR.IntraTransport(client)
        client.RegisterTransport(t2)

        # The subscription retries every 2.5 s
        connected = False
        for _ in range(150):
            if len(sub.GetConnectedClients()) > 0:
                connected = True
                break
            time.sleep(0.1)
        assert connected
        assert sub.GetDefaultClient().d1 == 1.5
        sub.Close()
    finally:
        client.Shutdown()
        server.Shutdown()
