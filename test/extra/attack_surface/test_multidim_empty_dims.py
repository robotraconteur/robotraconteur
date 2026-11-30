import numpy as np

from surface_util import start_tcp_server, start_tcp_client, tcp_url

# A multidimarray with an empty dims list (a 0-d array, one element) from a peer. The Python binding built the numpy
# shape with &dims[0] of an empty std::vector, which aborts on builds with libstdc++ assertions
# (-D_GLIBCXX_ASSERTIONS, enabled by several distributions' hardening flags). It must unpack as a 0-d array.

_robdef = """
service experimental.surface_multidim_empty_dims

object obj
    property double[*] m
end
"""


class _obj_impl(object):
    def __init__(self):
        self.m = np.array(2.5)


def test_multidim_with_empty_dims():
    server, _, port, _ = start_tcp_server(_robdef, "svc", _obj_impl(), "experimental.surface_multidim_empty_dims.obj")
    client, _ = start_tcp_client()
    try:
        c = client.ConnectService(tcp_url(port, "svc"))
        v = c.m
        assert v.shape == ()
        assert float(v) == 2.5
    finally:
        client.Shutdown()
        server.Shutdown()
