import pytest
import RobotRaconteur as RR

_robdef = """
service experimental.pod_dtype_leak

pod testpod
    field double[10-] a
end
"""


def test_varlen_pod_dtype_does_not_leak():
    # tracemalloc is not available on Python 2.7
    tracemalloc = pytest.importorskip("tracemalloc")
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceType(_robdef)

        def f():
            for _ in range(2000):
                node.GetPodDType("experimental.pod_dtype_leak.testpod")
        growth = []
        tracemalloc.start()
        try:
            f()
            for _ in range(5):
                before = tracemalloc.get_traced_memory()[0]
                f()
                growth.append(tracemalloc.get_traced_memory()[0] - before)
        finally:
            tracemalloc.stop()
        # Each call leaked a dtype object, about 95 bytes. tracemalloc also counts the timers of the
        # test service in other threads, but only a leak grows in every round.
        assert min(growth) < 50000
    finally:
        node.Shutdown()
