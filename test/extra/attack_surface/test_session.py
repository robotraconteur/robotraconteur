import RobotRaconteur as RR
import pytest
import threading
import time

from surface_util import start_tcp_server, start_tcp_client, tcp_url, wait_for

# Session and lock handling in ServerContext: KickUser, the MonitorEnter "Continue" handshake
# (MonitorContinueEnter on both ends), and releasing a sub-object while an object lock covers it
# (ServerContext_ObjectLock::ReleaseSkel).

_robdef = """
service experimental.surface_session

object root
    property double d1
    objref sub o2
    function void replace_o2()
end

object sub
    property double d2
end
"""

_authdata = "testuser1 0b91dec4fe98266a03b136b59219d0d6 objectlock\n" \
    "testuser2 841c4221c2e7e0cefbc0392a35222512 objectlock"


class _sub_impl(object):
    def __init__(self):
        self.d2 = 0.0


class _root_impl(object):
    def __init__(self, monitor_enter_delay=0.0):
        self.d1 = 0.0
        self._o2 = _sub_impl()
        self.monitor_enter_delay = monitor_enter_delay
        self._monitor = threading.Lock()

    def get_o2(self):
        return self._o2, "experimental.surface_session.sub"

    def replace_o2(self):
        RR.ServerContext.GetCurrentServerContext().ReleaseServicePath(
            RR.ServerContext.GetCurrentServicePath() + ".o2")
        self._o2 = _sub_impl()

    def RobotRaconteurMonitorEnter(self, timeout):
        # The server answers MonitorEnter with "Continue" when acquiring takes longer than 5 s, and the client then
        # polls with MonitorContinueEnter
        if self.monitor_enter_delay > 0:
            time.sleep(self.monitor_enter_delay)
        assert self._monitor.acquire(True, 30)

    def RobotRaconteurMonitorExit(self):
        self._monitor.release()


def _start(obj, policies=None):
    policy = RR.ServiceSecurityPolicy(RR.PasswordFileUserAuthenticator(_authdata),
                                      policies or {"requirevaliduser": "true", "allowobjectlock": "true"})
    return start_tcp_server(_robdef, "session", obj, "experimental.surface_session.root", security=policy)


def _connect(node, port, user, password, listener=None):
    return node.ConnectService(tcp_url(port, "session"), user, {"password": RR.VarValue(password, "string")},
                               listener)


def test_kick_user_removes_only_that_users_sessions():
    obj = _root_impl()
    server, _, port, ctx = _start(obj)
    clients = []
    disconnected = []
    try:
        def server_listener(ctx1, code, param):
            if code == RR.ServerServiceListenerEventType_ClientDisconnected:
                disconnected.append(param)
        ctx.AddServerServiceListener(server_listener)

        # Two sessions for testuser1, one for testuser2, one session of testuser1 holds an object lock
        stubs = {}
        for name, user, pw in [("a1", "testuser1", "testpass1"), ("a2", "testuser1", "testpass1"),
                               ("b", "testuser2", "testpass2")]:
            n, _ = start_tcp_client()
            clients.append(n)
            stubs[name] = (n, _connect(n, port, user, pw))
            stubs[name][1].d1 = 1.0
        stubs["a1"][0].RequestObjectLock(stubs["a1"][1].get_o2(), RR.RobotRaconteurObjectLockFlags_USER_LOCK)

        # KickUser removes the server endpoints; the clients are not notified, but their next requests fail
        ctx.KickUser("testuser1")
        assert wait_for(lambda: len(disconnected) == 2)
        for name in ("a1", "a2"):
            with pytest.raises(RR.RobotRaconteurException):
                stubs[name][1].d1 = 2.0
        # The kicked user's lock was released with its last session
        stubs["b"][1].get_o2().d2 = 4.0
        # testuser2 is not affected
        stubs["b"][1].d1 = 3.0
        assert stubs["b"][1].d1 == 3.0
        # Kicking an unknown user is a no-op
        ctx.KickUser("nobody")
        assert stubs["b"][1].d1 == 3.0
        assert len(disconnected) == 2
    finally:
        for n in clients:
            n.Shutdown()
        server.Shutdown()


def test_monitor_continue_enter():
    obj = _root_impl()
    server, _, port, _ = _start(obj)
    ca = cb = None
    try:
        ca, _ = start_tcp_client()
        cb, _ = start_tcp_client()
        ra = _connect(ca, port, "testuser1", "testpass1")
        rb = _connect(cb, port, "testuser2", "testpass2")

        ca.MonitorEnter(ra, -1)

        entered = threading.Event()
        exited = threading.Event()
        err = []

        # The client monitor lock is held by the thread that entered it, so B enters and exits on the same thread
        def b_thread():
            try:
                cb.MonitorEnter(rb, 30000)
                entered.set()
                rb.d1 = 5.0
                cb.MonitorExit(rb)
            except Exception as e:
                err.append(e)
                entered.set()
            exited.set()

        th = threading.Thread(target=b_thread)
        th.daemon = True
        th.start()

        # B is blocked behind A for longer than the server's 5 s acquire window, so the server answers "Continue"
        # at least once and B keeps polling with MonitorContinueEnter
        assert not entered.wait(7)
        ca.MonitorExit(ra)
        assert exited.wait(20)
        assert not err, str(err)
        th.join(5)

        # A can enter again after B left
        ca.MonitorEnter(ra, 10000)
        assert ra.d1 == 5.0
        ca.MonitorExit(ra)
    finally:
        for n in (ca, cb):
            if n is not None:
                n.Shutdown()
        server.Shutdown()


def test_release_locked_sub_object():
    obj = _root_impl()
    server, _, port, _ = _start(obj)
    ca = cb = None
    try:
        ca, _ = start_tcp_client()
        cb, _ = start_tcp_client()
        ra = _connect(ca, port, "testuser1", "testpass1")
        rb = _connect(cb, port, "testuser2", "testpass2")

        # Lock the root; the lock covers the sub-object o2 once it is created
        ca.RequestObjectLock(ra, RR.RobotRaconteurObjectLockFlags_USER_LOCK)
        o2a = ra.get_o2()
        o2a.d2 = 1.0

        with pytest.raises(RR.ObjectLockedException):
            rb.get_o2().d2 = 2.0

        # Releasing o2 while it is under the root's lock takes the ReleaseSkel path (not the lock root)
        ra.replace_o2()

        # The root lock still holds for the other user, and still applies to the new o2
        with pytest.raises(RR.ObjectLockedException):
            rb.d1 = 3.0
        with pytest.raises(RR.ObjectLockedException):
            rb.get_o2().d2 = 4.0
        ra.get_o2().d2 = 5.0

        ca.ReleaseObjectLock(ra)
        rb.d1 = 6.0
        rb.get_o2().d2 = 7.0
        assert ra.get_o2().d2 == 7.0
    finally:
        for n in (ca, cb):
            if n is not None:
                n.Shutdown()
        server.Shutdown()
