import RobotRaconteur as RR
import gc
import time
import weakref

# The predicate of a PipeBroadcaster is often a method of the service object, which owns the broadcaster. It must be
# released when the service is closed, or the object and the broadcaster keep each other alive.

_pipe_broadcaster_release_service_def = """
service experimental.pipe_broadcaster_release

object testobj
    pipe double testpipe [readonly]
end
"""


class _testobj_impl(object):
    def RRServiceObjectInit(self, ctx, service_path):
        self.testpipe.SetPredicate(self.predicate)

    def predicate(self, client_endpoint, index):
        return True


def _run_release(close_service):
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceType(_pipe_broadcaster_release_service_def)
        obj = _testobj_impl()
        ref = weakref.ref(obj)
        node.RegisterService(
            "test_service", "experimental.pipe_broadcaster_release.testobj", obj)
        del obj
        if close_service:
            node.CloseService("test_service")
    finally:
        node.Shutdown()

    for _ in range(500):
        gc.collect()
        if ref() is None:
            break
        time.sleep(0.01)
    assert ref() is None


def test_pipe_broadcaster_release_close_service():
    _run_release(True)


def test_pipe_broadcaster_release_node_shutdown():
    _run_release(False)
