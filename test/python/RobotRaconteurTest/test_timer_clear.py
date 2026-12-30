import RobotRaconteur as RR
import gc
import pytest
import time
import weakref

# A repeating timer keeps its handler after Stop(), so it can be started again. Clear() releases the handler. Without
# it, an object that owns a timer and handles its events is never released.


class _timer_owner(object):
    def __init__(self, node):
        self.count = 0
        self.timer = node.CreateTimer(0.01, self._handler)
        self.timer.Start()

    def _handler(self, ev):
        self.count += 1


class _stop_on_delete(object):
    def __init__(self, timers):
        self.timers = timers

    def __call__(self, ev):
        pass

    def __del__(self):
        self.timers[0].TryStop()
        self.timers.append(None)


def _wait_for(f):
    for _ in range(500):
        gc.collect()
        if f():
            return True
        time.sleep(0.01)
    return False


def _run_timer_owner(node):
    owner = _timer_owner(node)
    assert _wait_for(lambda: owner.count > 1)
    owner.timer.Stop()
    # The handler is kept, the timer can be started again
    count = owner.count
    owner.timer.Start()
    assert _wait_for(lambda: owner.count > count)
    owner.timer.Stop()
    owner.timer.Clear()
    with pytest.raises(RR.InvalidOperationException):
        owner.timer.Start()
    return weakref.ref(owner)


def test_timer_clear_releases_handler():
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        ref = _run_timer_owner(node)
        assert _wait_for(lambda: ref() is None)
    finally:
        node.Shutdown()


def test_timer_clear_handler_uses_timer():
    # The handler is released by Clear(), and uses the timer when it is deleted
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        timers = []
        timers.append(node.CreateTimer(10, _stop_on_delete(timers)))
        timers[0].Start()
        timers[0].Clear()
        assert _wait_for(lambda: len(timers) == 2)
        assert not timers[0].IsRunning()
    finally:
        node.Shutdown()
