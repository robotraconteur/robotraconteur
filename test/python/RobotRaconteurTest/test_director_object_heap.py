import RobotRaconteur as RR
import sys
import threading
import time

from RobotRaconteur import RobotRaconteurPython as RRN
from RobotRaconteur.RobotRaconteurPythonUtil import AsyncTimerEventReturnDirectorImpl

# Directors handed to the native side are kept alive by the Python object heap (PythonObjectHeap), as RRObjectHeap
# does for Java and .NET, instead of __disown__(). The SWIG wrapper of __disown__() released the GIL and then
# incremented the director's reference count, so a thread using the same object at that moment could make the
# increment get lost. The director's Python object was then freed while the native director still used it.

_object_heap_test_service_def = """
service experimental.director_object_heap_test

object testobj
    pipe double testpipe
    wire double testwire
end
"""

_server_flags = RR.RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT \
    | RR.RobotRaconteurNodeSetupFlags_INTRA_TRANSPORT_START_SERVER \
    | RR.RobotRaconteurNodeSetupFlags_DISABLE_STRINGTABLE

_client_flags = RR.RobotRaconteurNodeSetupFlags_ENABLE_INTRA_TRANSPORT \
    | RR.RobotRaconteurNodeSetupFlags_DISABLE_STRINGTABLE


class _testobj_impl(object):
    def __init__(self):
        self.pipe_eps = []
        self.wire_conns = []

    def RRServiceObjectInit(self, ctx, service_path):
        self.testpipe.PipeConnectCallback = self.pipe_eps.append
        self.testwire.WireConnectCallback = self.wire_conns.append


def _refcounts(directors):
    # In a helper, so the comprehension variable (which Python 2 leaks) holds a tuple, not a director
    return [sys.getrefcount(x[0]) for x in directors]


def _wait_heap_count(count):
    # Directors are released on Robot Raconteur threads, after the operations that held them complete
    for _ in range(500):
        if RRN.PythonObjectHeap.GetObjectCount() <= count:
            return True
        time.sleep(0.01)
    return False


def test_director_object_heap_released():
    heap_count = RRN.PythonObjectHeap.GetObjectCount()

    obj = _testobj_impl()
    server_node = RR.RobotRaconteurNode()
    server_node.SetNodeID(RR.NodeID("2f7c9d4e-3b1a-4c8e-9f60-7d5e1a2b3c4d"))
    server_node.Init()
    server_node.RegisterServiceType(_object_heap_test_service_def)
    server_node.RegisterService(
        "test_service", "experimental.director_object_heap_test.testobj", obj)
    server_setup = RR.RobotRaconteurNodeSetup(
        "director_object_heap_server", 0, flags=_server_flags, node=server_node)

    client_node = RR.RobotRaconteurNode()
    client_node.Init()
    client_setup = RR.RobotRaconteurNodeSetup(
        "", 0, flags=_client_flags, node=client_node)

    url = "rr+intra:///?nodename=director_object_heap_server&service=test_service"
    with client_setup, server_setup:
        c = client_node.ConnectService(url)
        # The stub's director is in the heap. The heap count can't show this: directors left by earlier tests in the
        # same process are still being released on other threads, so the count may drop below heap_count meanwhile.
        assert c.rrinnerstub.GetObjectHeapID() != 0

        ep = c.testpipe.Connect(-1)
        conn = c.testwire.Connect()
        done = threading.Event()
        for i in range(20):
            ep.AsyncSendPacket(float(i), lambda pnum, err: None)
        ep.AsyncSendPacket(20.0, lambda pnum, err: done.set())
        assert done.wait(5)
        conn.OutValue = 1.0

        fired = threading.Event()
        timer = client_node.CreateTimer(0.01, lambda ev: fired.set(), True)
        timer.Start()
        assert fired.wait(5)

        sub = client_node.SubscribeService(url)
        wire_sub = sub.SubscribeWire("testwire")
        pipe_sub = sub.SubscribePipe("testpipe")
        sub.GetDefaultClientWait(5)

        ep.Close()
        conn.Close()
        wire_sub.Close()
        pipe_sub.Close()
        sub.Close()
        client_node.DisconnectService(c)
        del ep, conn, timer, sub, wire_sub, pipe_sub, c

    # Every director the nodes held has been released, and the heap holds nothing for them
    assert _wait_heap_count(heap_count)


def test_director_object_heap_reference_count():
    # Add directors to the heap while another thread, holding the GIL, keeps using the newest one. Each must end
    # with exactly the expected reference count: none may be lost or gained.
    node = RR.RobotRaconteurNode()
    node.Init()
    try:
        heap_count = RRN.PythonObjectHeap.GetObjectCount()
        current = [None]
        stop = [False]

        def touch():
            while not stop[0]:
                o = current[0]
                for _ in range(200):
                    y = o
                    del y
                del o

        t = threading.Thread(target=touch)
        t.start()
        directors = []
        try:
            deadline = time.time() + 2
            while time.time() < deadline and len(directors) < 50000:
                d = AsyncTimerEventReturnDirectorImpl(lambda ev: None)
                current[0] = d
                directors.append((d, RRN._AddDirectorToObjectHeap(d)))
            current[0] = None
            del d
        finally:
            stop[0] = True
            t.join()

        heap_ids = set(x[1] for x in directors)
        assert len(heap_ids) == len(directors)
        assert 0 not in heap_ids
        # References: the list's tuple, the heap and getrefcount's argument
        assert set(_refcounts(directors)) == set([3])

        # Hand each director to a timer that is never started. Releasing the timer releases the director and its
        # heap reference.
        for x in directors:
            timer = node._CreateTimer(1.0, True, x[0], x[1])
            del timer
        del x
        assert _wait_heap_count(heap_count)
        assert set(_refcounts(directors)) == set([2])
    finally:
        node.Shutdown()
