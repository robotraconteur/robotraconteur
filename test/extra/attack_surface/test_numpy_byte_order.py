import numpy as np

from surface_util import start_tcp_server, start_tcp_client, tcp_url

# The Python binding packed numpy arrays by copying their raw bytes after checking only the element type, so an array
# in non-native byte order (dtype '>f8' on a little-endian host, as np.frombuffer/np.fromfile give for big-endian
# data) was sent byte-swapped. It must be converted to native order.

_robdef = """
service experimental.surface_numpy_byte_order

object obj
    property double[] a
    property double[*] m
end
"""


class _obj_impl(object):
    def __init__(self):
        self.a = np.zeros(0)
        self.m = np.zeros((0, 0))


def test_numpy_non_native_byte_order():
    obj = _obj_impl()
    server, _, port, _ = start_tcp_server(_robdef, "svc", obj, "experimental.surface_numpy_byte_order.obj")
    client, _ = start_tcp_client()
    try:
        c = client.ConnectService(tcp_url(port, "svc"))
        swapped = np.arange(4, dtype=np.float64).astype(np.dtype(np.float64).newbyteorder())
        c.a = swapped
        np.testing.assert_array_equal(obj.a, [0.0, 1.0, 2.0, 3.0])
        swapped2 = np.asfortranarray(np.arange(6, dtype=np.float64).reshape(2, 3)).astype(
            np.dtype(np.float64).newbyteorder(), order="F")
        c.m = swapped2
        np.testing.assert_array_equal(obj.m, np.arange(6, dtype=np.float64).reshape(2, 3))
    finally:
        client.Shutdown()
        server.Shutdown()
