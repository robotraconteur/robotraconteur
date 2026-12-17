import os
import socket
import subprocess
import tempfile
import time

import pytest

import RobotRaconteur as RR
from RobotRaconteur.Client import RRN

from .ServiceTest import testroot_impl
from .ServiceTestClient import ServiceTestClient

# Tests of the ManagedTransport Python wrapper.
#
# The argument and environment tests always run. The service tests need an external broker,
# e.g. the Rust robotraconteur-managed-broker, and are skipped unless ROBOTRACONTEUR_TEST_MANAGED_BROKER
# is set to the broker executable.

_BROKER_EXE = os.environ.get("ROBOTRACONTEUR_TEST_MANAGED_BROKER", None)
_SCHEME = "rr+pytest"
_SERVER_NODENAME = "managed_python_server"

requires_broker = pytest.mark.skipif(
    not _BROKER_EXE, reason="ROBOTRACONTEUR_TEST_MANAGED_BROKER not set")


def _new_node():
    n = RR.RobotRaconteurNode()
    n.Init()
    return n


def test_managed_transport_invalid_arguments():
    n = _new_node()
    try:
        for schemes in ([], ["Bad Scheme"], ["rr+tcp"], ["rr+a", "rr+a"]):
            with pytest.raises((RR.InvalidArgumentException, ValueError)):
                t = RR.ManagedTransport(n, "/nonexistent/broker.sock", schemes)
                t.Start()
        with pytest.raises((RR.InvalidArgumentException, ValueError)):
            t = RR.ManagedTransport(n, "/nonexistent/broker.sock", [
                                    _SCHEME], {"unknown_option": "1"})
            t.Start()
        with pytest.raises((RR.InvalidArgumentException, ValueError)):
            t = RR.ManagedTransport(n, "", [_SCHEME])
            t.Start()
    finally:
        n.Shutdown()


def test_managed_transport_unreachable_broker():
    n = _new_node()
    try:
        d = tempfile.mkdtemp()
        t = RR.ManagedTransport(n, os.path.join(d, "missing.sock"), [
                                _SCHEME], {"start_timeout": "2000"})
        n.RegisterTransport(t)
        with pytest.raises(RR.RobotRaconteurException):
            t.Start()
        assert not t.IsBrokerConnected()
        t.Close()
    finally:
        n.Shutdown()


def test_managed_transport_create_from_environment_unset(monkeypatch):
    monkeypatch.delenv("ROBOTRACONTEUR_MANAGED_BROKERS", raising=False)
    n = _new_node()
    try:
        assert RR.ManagedTransport.CreateFromEnvironment(n) == []
    finally:
        n.Shutdown()


class _ManagedSecurityAdapter:
    """Stands in for the TcpTransport that testroot_impl.func3 queries for peer identity"""

    def __init__(self, transport):
        self._transport = transport

    def IsTransportConnectionSecure(self, endpoint):
        return True

    def IsSecurePeerIdentityVerified(self, endpoint):
        return self._transport.IsSecurePeerIdentityVerified(endpoint)

    def GetSecurePeerIdentity(self, endpoint):
        return self._transport.GetSecurePeerIdentity(endpoint)


def _wait_for_socket(path, proc, timeout=10):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if proc.poll() is not None:
            raise RuntimeError("Broker exited with code %d" % proc.returncode)
        if os.path.exists(path):
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            try:
                s.connect(path)
                return
            except OSError:
                pass
            finally:
                s.close()
        time.sleep(0.05)
    raise RuntimeError("Timed out waiting for broker socket")


@pytest.fixture(scope="module", params=["direct", "relay"])
def managed_system(request):
    d = tempfile.mkdtemp(prefix="rr-managed-pytest-")
    sock = os.path.join(d, "broker.sock")
    args = [_BROKER_EXE, "--socket", sock, "--scheme", _SCHEME]
    if request.param == "relay":
        args.append("--force-relay")
    proc = subprocess.Popen(args)
    server_node = None
    client_transport = None
    try:
        _wait_for_socket(sock, proc)

        server_node = _new_node()
        server_node.RegisterServiceTypesFromFiles(["com.robotraconteur.testing.TestService2",
                                                   "com.robotraconteur.testing.TestService1",
                                                   "com.robotraconteur.testing.TestService3",
                                                   "com.robotraconteur.testing.TestService4",
                                                   "com.robotraconteur.testing.TestService5"])
        server_transport = RR.ManagedTransport(server_node, sock, [_SCHEME], {
                                               "nodename": _SERVER_NODENAME})
        server_node.RegisterTransport(server_transport)
        server_transport.Start()
        server_node.RegisterService("RobotRaconteurTestService", "com.robotraconteur.testing.TestService1.testroot",
                                    testroot_impl(_ManagedSecurityAdapter(server_transport)))

        client_transport = RR.ManagedTransport(RRN, sock, [_SCHEME], {
                                               "role": "client"})
        RRN.RegisterTransport(client_transport)
        client_transport.Start()

        yield {"mode": request.param, "server_node": server_node, "server_transport": server_transport,
               "client_transport": client_transport}
    finally:
        if client_transport is not None:
            client_transport.Close()
        if server_node is not None:
            server_node.Shutdown()
        proc.terminate()
        proc.wait(10)


def _service_url(service="RobotRaconteurTestService"):
    return "%s:///?nodename=%s&service=%s" % (_SCHEME, _SERVER_NODENAME, service)


@requires_broker
def test_managed_transport_connected(managed_system):
    t = managed_system["client_transport"]
    assert t.IsBrokerConnected()
    assert list(t.GetSchemes()) == [_SCHEME]
    assert not t.GetBrokerNodeID().IsAnyNode()
    assert _SCHEME in list(managed_system["server_transport"].GetServerListenUrls())[0]


@requires_broker
def test_managed_transport_service_test(managed_system):
    c = ServiceTestClient()
    c.ConnectService(_service_url())
    try:
        c.TestProperties()
        c.TestFunctions()
        c.TestEvents()
        c.TestObjRefs()
        c.TestPipes()
        c.TestCallbacks()
        c.TestWires()
        c.TestMemories()
    finally:
        c.DisconnectService()


@requires_broker
def test_managed_transport_attestation(managed_system):
    t = managed_system["client_transport"]
    o = RRN.ConnectService(_service_url())
    try:
        attrs = t.GetConnectionAttributes(o)
        assert attrs["mode"] == managed_system["mode"]
        assert attrs["scheme"] == _SCHEME
        assert t.IsSecurePeerIdentityVerified(o)
        assert t.GetSecurePeerIdentity(o) == \
            managed_system["server_node"].NodeID.ToString()
    finally:
        RRN.DisconnectService(o)


@requires_broker
def test_managed_transport_discovery(managed_system):
    res = RRN.FindServiceByType(
        "com.robotraconteur.testing.TestService1.testroot", [_SCHEME])
    names = [(r.NodeName, r.Name) for r in res]
    assert (_SERVER_NODENAME, "RobotRaconteurTestService") in names
    url = [r for r in res if r.NodeName == _SERVER_NODENAME][0].ConnectionURL[0]
    assert url.startswith(_SCHEME + ":")
    o = RRN.ConnectService(url)
    RRN.DisconnectService(o)
