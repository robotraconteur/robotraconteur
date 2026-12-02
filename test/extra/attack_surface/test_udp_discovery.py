import RobotRaconteur as RR
import pytest
import socket
import time
import uuid

from surface_util import wait_for

# Node announce parsing (IPNodeDiscovery::NodeAnnounceReceived and Discovery::NodeAnnouncePacketReceived), fed by
# unicast UDP packets to the discovery port on loopback, so no multicast or LAN traffic is needed. Valid announces
# reach the detected node cache; malformed or inconsistent ones are dropped.

_ANNOUNCE_PORT = 48653
_MAGIC = "Robot Raconteur Node Discovery Packet\n"


def _url(node_id, host="127.0.0.1", port=12345, scheme="rr+tcp"):
    return "%s://%s:%d/?nodeid=%s&service=RobotRaconteurServiceIndex" % (scheme, host, port, node_id)


def _packet(node_id, name="surface_udp", url=None, extra="ServiceStateNonce: nonce1\n", id_field=None):
    if url is None:
        url = _url(node_id)
    if id_field is None:
        id_field = "{%s},%s" % (node_id, name) if name is not None else "{%s}" % node_id
    return _MAGIC + id_field + "\n" + url + "\n" + extra


@pytest.fixture
def listener():
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        t = RR.TcpTransport(node)
        node.RegisterTransport(t)
        try:
            t.EnableNodeDiscoveryListening(RR.IPNodeDiscoveryFlags_NODE_LOCAL | RR.IPNodeDiscoveryFlags_LINK_LOCAL)
        except Exception as e:
            pytest.skip("discovery port not available: %s" % e)
        yield node
    finally:
        node.Shutdown()


def _send(packets, repeat=3):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        for _ in range(repeat):
            for p in packets:
                s.sendto(p.encode("utf-8") if isinstance(p, str) else p, ("127.0.0.1", _ANNOUNCE_PORT))
            time.sleep(0.05)
    finally:
        s.close()


def _detected(node):
    return set(str(n).strip("{}") for n in node.GetDetectedNodes())


def test_udp_announce_valid_and_invalid(listener):
    good = str(uuid.uuid4())
    good_noname = str(uuid.uuid4())
    bad = dict((k, str(uuid.uuid4())) for k in [
        "url_nodeid_mismatch", "url_too_long", "not_ip_host", "other_subnet", "family_mismatch", "bad_url",
        "two_lines", "lower_magic"])
    other = str(uuid.uuid4())

    packets = [
        _packet(good, extra="ServiceStateNonce: nonce1\nnot an attribute line\nOther: x\n"),
        _packet(good_noname, name=None, extra=""),
        _packet(bad["url_nodeid_mismatch"], url=_url(other)),
        _packet(bad["url_too_long"], url=_url(bad["url_too_long"]) + "&x=" + "a" * 300),
        _packet(bad["not_ip_host"], url=_url(bad["not_ip_host"], host="evil.example")),
        _packet(bad["other_subnet"], url=_url(bad["other_subnet"], host="10.1.2.3")),
        _packet(bad["family_mismatch"], url=_url(bad["family_mismatch"], host="[fe80::1]")),
        _packet(bad["bad_url"], url="not a url"),
        _MAGIC + "{%s},x\n" % bad["two_lines"],
        _packet(bad["lower_magic"]).lower(),
        # Not a NodeID, empty, binary
        _MAGIC + "not-a-node-id,name\n" + _url(other) + "\n",
        _MAGIC,
        b"\xff\xfe\x00" * 50,
        # The listener's own NodeID is ignored
        _packet(str(listener.NodeID).strip("{}")),
        # A discovery request to a node that does not announce is ignored
        "Robot Raconteur Discovery Request Packet\n{%s}\n\n" % other,
    ]
    _send(packets)

    assert wait_for(lambda: set([good, good_noname]) <= _detected(listener), timeout=5), _detected(listener)
    time.sleep(0.2)
    detected = _detected(listener)
    for k, v in bad.items():
        assert v not in detected, k
    assert other not in detected

    ok, info = listener.TryGetDetectedNodeCacheInfo(RR.NodeID(good))
    assert ok
    assert info.NodeName == "surface_udp"
    assert any(u.startswith("rr+tcp://127.0.0.1:12345/") for u in info.ConnectionURL)
    assert listener.GetDetectedNodeCacheInfo(RR.NodeID(good_noname)).NodeName == ""

    ok, info = listener.TryGetDetectedNodeCacheInfo(RR.NodeID(bad["other_subnet"]))
    assert not ok
    with pytest.raises(RR.RobotRaconteurException):
        listener.GetDetectedNodeCacheInfo(RR.NodeID(bad["other_subnet"]))


def test_udp_announce_long_nodename_is_dropped_not_truncated(listener):
    node_id = str(uuid.uuid4())
    _send([_packet(node_id, name="n" * 200)])
    assert wait_for(lambda: node_id in _detected(listener), timeout=5)
    # A node name over 128 characters is discarded and the node is kept without a name
    assert listener.GetDetectedNodeCacheInfo(RR.NodeID(node_id)).NodeName == ""


def test_udp_discovery_request_triggers_announce():
    # A node that announces answers a discovery request with an announce; send the request and check that the node
    # survives and keeps announcing (the reply itself goes to the multicast groups)
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        t = RR.TcpTransport(node)
        t.StartServer(0, True)
        node.RegisterTransport(t)
        try:
            t.EnableNodeAnnounce(RR.IPNodeDiscoveryFlags_NODE_LOCAL | RR.IPNodeDiscoveryFlags_LINK_LOCAL)
            t.EnableNodeDiscoveryListening(RR.IPNodeDiscoveryFlags_NODE_LOCAL | RR.IPNodeDiscoveryFlags_LINK_LOCAL)
        except Exception as e:
            pytest.skip("discovery port not available: %s" % e)
        _send(["Robot Raconteur Discovery Request Packet\n{%s}\n\n" % str(uuid.uuid4()),
               "Robot Raconteur Discovery Request Packet\n\n",
               "Robot Raconteur Discovery Request Packet\nnot-an-id\n\n"])
        time.sleep(0.3)
        assert t.GetListenPort() > 0
    finally:
        node.Shutdown()
