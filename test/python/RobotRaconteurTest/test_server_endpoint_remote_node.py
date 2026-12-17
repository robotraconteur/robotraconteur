import RobotRaconteur as RR
import pytest

_robdef = """
service experimental.server_endpoint_remote_node

object testobj
    function string remote_node()
end
"""


class _testobj_impl(object):
    def remote_node(self):
        nodeid = RR.ServerEndpoint.GetCurrentRemoteNodeID()
        assert isinstance(nodeid, RR.NodeID)
        return nodeid.ToString("D") + "," + RR.ServerEndpoint.GetCurrentRemoteNodeName()


def _connect(server_name, client_name):
    server = RR.RobotRaconteurNode()
    server.Init()
    server.SetNodeName(server_name)
    t1 = RR.IntraTransport(server)
    server.RegisterTransport(t1)
    t1.StartServer()
    server.RegisterServiceType(_robdef)
    server.RegisterService("service1", "experimental.server_endpoint_remote_node.testobj", _testobj_impl())

    client = RR.RobotRaconteurNode()
    if client_name:
        client.SetNodeName(client_name)
    client.Init()
    t2 = RR.IntraTransport(client)
    client.RegisterTransport(t2)
    c = client.ConnectService("rr+intra:///?nodename=" + server_name + "&service=service1")
    return server, client, c


def test_server_endpoint_remote_node():
    server, client, c = _connect("server_endpoint_remote_node_server", "server_endpoint_remote_node_client")
    try:
        assert c.remote_node() == client.NodeID.ToString("D") + ",server_endpoint_remote_node_client"
    finally:
        client.Shutdown()
        server.Shutdown()


def test_server_endpoint_remote_node_unnamed_client():
    server, client, c = _connect("server_endpoint_remote_node_server2", None)
    try:
        assert c.remote_node() == client.NodeID.ToString("D") + ","
    finally:
        client.Shutdown()
        server.Shutdown()


def test_server_endpoint_remote_node_outside_request():
    with pytest.raises(RR.InvalidOperationException):
        RR.ServerEndpoint.GetCurrentRemoteNodeID()
    with pytest.raises(RR.InvalidOperationException):
        RR.ServerEndpoint.GetCurrentRemoteNodeName()
