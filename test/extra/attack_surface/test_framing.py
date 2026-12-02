import RobotRaconteur as RR
import numpy as np
import pytest
import threading

from surface_util import start_tcp_server, start_tcp_client, tcp_url, TcpProxy

# Message framing on the TCP stream transport (ASIOStreamBaseTransport): the non-async message I/O path
# (DisableAsyncMessageIO), Message2 vs Message4 and string table negotiation, and receive buffering when several
# messages, or parts of messages, arrive in one read. A proxy changes the chunking of the byte stream between two
# real nodes, so no message is built by hand.

_robdef = """
service experimental.surface_framing

object obj
    property int32 p
    function double[] echo(double[] a)
    function string echo_str(string s)
end
"""


class _obj_impl(object):
    def __init__(self):
        self.p = 0

    def echo(self, a):
        return a

    def echo_str(self, s):
        return s


def _apply(opts):
    def configure(t):
        t.DisableAsyncMessageIO = opts.get("no_async", False)
        t.DisableMessage4 = opts.get("no_msg4", False)
        t.DisableStringTable = opts.get("no_string_table", False)
    return configure


_transport_cases = [
    ("default", {}, {}),
    ("client_no_async", {"no_async": True}, {}),
    ("server_no_async", {}, {"no_async": True}),
    ("both_no_async", {"no_async": True}, {"no_async": True}),
    ("both_msg2", {"no_msg4": True}, {"no_msg4": True}),
    ("both_msg2_no_async", {"no_msg4": True, "no_async": True}, {"no_msg4": True, "no_async": True}),
    ("client_msg2", {"no_msg4": True}, {}),
    ("client_no_string_table", {"no_string_table": True}, {}),
    ("server_no_string_table_no_async", {}, {"no_string_table": True, "no_async": True}),
]

# (mode, large array length) - the split mode forwards a few bytes at a time, so keep its payload small
_proxy_modes = [("pass", 300000), ("coalesce", 300000), ("split", 2000)]


@pytest.mark.parametrize("name,client_opts,server_opts", _transport_cases, ids=[c[0] for c in _transport_cases])
@pytest.mark.parametrize("mode,large_len", _proxy_modes, ids=[m[0] for m in _proxy_modes])
def test_framing_roundtrip(name, client_opts, server_opts, mode, large_len):
    server, _, port, _ = start_tcp_server(_robdef, "framing", _obj_impl(), "experimental.surface_framing.obj",
                                          configure=_apply(server_opts))
    proxy = None
    client = None
    try:
        proxy = TcpProxy(port, mode=mode, chunk=5)
        client, _ = start_tcp_client(configure=_apply(client_opts))
        c = client.ConnectService(tcp_url(proxy.port, "framing"))

        # Sync calls, including an array larger than the transport send and receive buffers
        a = np.arange(large_len, dtype=np.float64)
        np.testing.assert_array_equal(c.echo(a), a)
        assert c.echo_str(u"framing é中") == u"framing é中"
        c.p = 1234
        assert c.p == 1234

        # Many requests in flight at once, so replies are queued back to back on the stream and several of them
        # (and parts of the next one) are received in one read
        n = 50
        done = threading.Event()
        results = {}
        lock = threading.Lock()

        def make_handler(i):
            def h(ret, err):
                with lock:
                    results[i] = (ret, err)
                    if len(results) == n:
                        done.set()
            return h

        for i in range(n):
            arr = np.full(1 + (i * 37) % 300, float(i))
            c.async_echo(arr, make_handler(i), 30)
        assert done.wait(60), "only %d of %d replies received" % (len(results), n)
        for i in range(n):
            ret, err = results[i]
            assert err is None, "request %d failed: %s" % (i, err)
            np.testing.assert_array_equal(ret, np.full(1 + (i * 37) % 300, float(i)))

        client.DisconnectService(c)
    finally:
        if client is not None:
            client.Shutdown()
        if proxy is not None:
            proxy.close()
        server.Shutdown()
