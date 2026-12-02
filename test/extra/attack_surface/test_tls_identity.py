import RobotRaconteur as RR
import os
import pytest
import subprocess
import sys
import textwrap

from surface_util import start_tcp_server, start_tcp_client, tcp_url

# TLS peer identity queries on TcpTransport (by object on the client, by endpoint inside a service call), on TLS
# and plain connections, and the ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT* switches in OpenSSLAuthContext::InitCA.
# Needs the CI node identities (testprog_tls1..3), like the other tests in test/extra/tcp_tls.

_robdef = """
service experimental.surface_tls

object obj
    function string server_view()
end
"""


class _obj_impl(object):
    def __init__(self, transport):
        self.transport = transport

    def server_view(self):
        ep = RR.ServerEndpoint.GetCurrentEndpoint()
        t = self.transport
        secure = t.IsTransportConnectionSecure(ep)
        verified = t.IsSecurePeerIdentityVerified(ep)
        ident = t.GetSecurePeerIdentity(ep) if verified else ""
        return "%s,%s,%s" % (secure, verified, ident)


def test_tls_peer_identity_queries():
    server = RR.RobotRaconteurNode()
    server.Init()
    client_verified = RR.RobotRaconteurNode()
    client_verified.Init()
    client_anon = RR.RobotRaconteurNode()
    client_anon.Init()

    tls_client_flags = RR.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT \
        | RR.RobotRaconteurNodeSetupFlags_LOAD_TLS_CERT
    client_override = RR.RobotRaconteurNodeSetupFlags_CLIENT_DEFAULT_ALLOWED_OVERRIDE

    server_setup = RR.SecureServerNodeSetup("testprog_tls1", 0, node=server)
    verified_setup = RR.RobotRaconteurNodeSetup(node_name="testprog_tls2", tcp_port=0, flags=tls_client_flags,
                                                allowed_overrides=client_override, node=client_verified)
    anon_setup = RR.ClientNodeSetup(node=client_anon)

    with server_setup, verified_setup, anon_setup:
        st = server_setup.tcp_transport
        server.RegisterServiceType(_robdef)
        server.RegisterService("tls", "experimental.surface_tls.obj", _obj_impl(st))
        port = st.GetListenPort()
        url = "rrs+tcp://localhost:%d?service=tls" % port
        server_id = str(server.NodeID)

        # A client with a node certificate: both ends verify each other
        c = client_verified.ConnectService(url)
        ct = verified_setup.tcp_transport
        assert ct.IsTransportConnectionSecure(c)
        assert ct.IsSecurePeerIdentityVerified(c)
        assert ct.GetSecurePeerIdentity(c) == server_id
        secure, verified, ident = c.server_view().split(",")
        assert secure == "True" and verified == "True"
        assert ident == str(client_verified.NodeID)
        client_verified.DisconnectService(c)

        # A client without a certificate: encrypted, the client verifies the server, the server cannot verify the
        # client
        c = client_anon.ConnectService(url)
        ct = anon_setup.tcp_transport
        assert ct.IsTransportConnectionSecure(c)
        assert ct.IsSecurePeerIdentityVerified(c)
        assert ct.GetSecurePeerIdentity(c) == server_id
        secure, verified, ident = c.server_view().split(",")
        assert secure == "True" and verified == "False" and ident == ""
        client_anon.DisconnectService(c)


def test_plain_connection_peer_identity_queries():
    server, st, port, _ = start_tcp_server(_robdef, "plain", _obj_impl(None), "experimental.surface_tls.obj")
    client = None
    try:
        client, ct = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "plain"))
        assert not ct.IsTransportConnectionSecure(c)
        assert not ct.IsSecurePeerIdentityVerified(c)
        with pytest.raises(RR.RobotRaconteurException):
            ct.GetSecurePeerIdentity(c)
    finally:
        if client is not None:
            client.Shutdown()
        server.Shutdown()


_root_probe = textwrap.dedent("""
    import RobotRaconteur as RR
    robdef = "service experimental.surface_tls_root\\n\\nobject obj\\n    property int32 p\\nend\\n"
    class O(object):
        def __init__(self):
            self.p = 1
    server = RR.RobotRaconteurNode()
    server.Init()
    client = RR.RobotRaconteurNode()
    client.Init()
    with RR.SecureServerNodeSetup("testprog_tls1", 0, node=server) as s, RR.ClientNodeSetup(node=client):
        server.RegisterServiceType(robdef)
        server.RegisterService("root", "experimental.surface_tls_root.obj", O())
        url = "rrs+tcp://localhost:%d?service=root" % s.tcp_transport.GetListenPort()
        try:
            c = client.ConnectService(url)
            assert c.p == 1
            print("RESULT connected")
        except Exception as e:
            print("RESULT failed " + type(e).__name__)
""")


def _probe_root(env_updates):
    env = dict(os.environ)
    for k in ("ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT", "ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2015",
              "ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2020"):
        env.pop(k, None)
    env.update(env_updates)
    p = subprocess.run([sys.executable, "-c", _root_probe], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=120)
    out = p.stdout.decode("utf-8", errors="replace")
    lines = [l for l in out.splitlines() if l.startswith("RESULT ")]
    assert lines, out
    return lines[-1][len("RESULT "):].startswith("connected")


def test_no_default_root_cert_switches():
    # With the built in roots, the CI node certificates verify
    assert _probe_root({})
    # Disabling both built in roots makes them untrusted, with any spelling the parser accepts
    for v in ("1", "true", " TRUE "):
        assert not _probe_root({"ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT": v}), v
    # Values other than true/1 leave the roots enabled
    assert _probe_root({"ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT": "0"})
    # The CI certificates chain to exactly one of the two built in roots
    r2015 = _probe_root({"ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2015": "1"})
    r2020 = _probe_root({"ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2020": "1"})
    assert r2015 != r2020
    # Disabling the root that signs them, and the other one, is the same as disabling both
    assert not _probe_root({"ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2015": "1",
                            "ROBOTRACONTEUR_NO_DEFAULT_ROOT_CERT_2020": "true"})
