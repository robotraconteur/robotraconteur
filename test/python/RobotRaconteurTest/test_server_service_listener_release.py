import RobotRaconteur as RR
import gc
import time
import weakref

from RobotRaconteur.RobotRaconteurPythonUtil import WrappedServerServiceListenerDirector

# The listener director holds the ServerContext, which holds the listener. It must be released when the service is
# closed, or the context, the listener and everything the listener refers to are leaked.

_listener_release_service_def = """
service experimental.listener_release_test

object testobj
    property double d1
end
"""


class _testobj_impl(object):
    d1 = 0.0


class _listener(object):
    def __init__(self):
        self.events = []

    def __call__(self, ctx, code, endpoint):
        self.events.append(code)


class _raising_listener(_listener):
    def __call__(self, ctx, code, endpoint):
        _listener.__call__(self, ctx, code, endpoint)
        raise Exception("Test listener error")


def _run_listener_release(listener_type, close_service):
    listeners = [_listener(), listener_type()]
    events = [l.events for l in listeners]
    refs = [weakref.ref(l) for l in listeners]

    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceType(_listener_release_service_def)
        ctx = node.RegisterService(
            "test_service", "experimental.listener_release_test.testobj", _testobj_impl())
        for l in listeners:
            ctx.AddServerServiceListener(l)
        # The Python object heap keeps a director alive until the native side releases it
        refs.extend([weakref.ref(d) for d in gc.get_objects()
                     if isinstance(d, WrappedServerServiceListenerDirector) and d.callback in listeners])
        assert len(refs) == 4
        del ctx, l, listeners
        gc.collect()
        assert all(r() is not None for r in refs)
        if close_service:
            node.CloseService("test_service")
    finally:
        node.Shutdown()

    closed = [RR.ServerServiceListenerEventType_ServiceClosed]
    assert events == [closed, closed]

    for _ in range(500):
        gc.collect()
        if all(r() is None for r in refs):
            break
        time.sleep(0.01)
    assert all(r() is None for r in refs)


def test_listener_released_close_service():
    _run_listener_release(_listener, True)


def test_listener_released_node_shutdown():
    _run_listener_release(_listener, False)


def test_listener_released_after_exception():
    _run_listener_release(_raising_listener, True)
