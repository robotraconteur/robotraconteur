import RobotRaconteur as RR
import threading

from surface_util import start_tcp_server, start_tcp_client, tcp_url

# Asynchronous generator client calls (GeneratorClientBase::AsyncNextBase, AsyncAbort, AsyncClose): normal
# completion with StopIteration, abort part way, a server-side error, and a two-way generator.

_robdef = """
service experimental.surface_gen

object obj
    function double{generator} count(int32 n)
    function double{generator} accumulate(double{generator} values)
    function double{generator} failing()
end
"""


class _count_gen(object):
    # Follows the Generator contract: Next() after Abort() raises OperationAbortedException, after Close()
    # StopIterationException (the server keeps the generator registered after a successful Abort or Close)
    def __init__(self, n, events):
        self.i = 0
        self.n = n
        self.events = events
        self.state = None

    def Next(self):
        if self.state == "abort":
            raise RR.OperationAbortedException("aborted")
        if self.state == "close" or self.i >= self.n:
            raise RR.StopIterationException("done")
        self.i += 1
        return float(self.i)

    def Abort(self):
        self.state = "abort"
        self.events.append("abort")

    def Close(self):
        self.state = "close"
        self.events.append("close")


class _acc_gen(object):
    def __init__(self):
        self.total = 0.0

    def Next(self, v):
        self.total += v
        return self.total

    def Abort(self):
        pass

    def Close(self):
        pass


class _failing_gen(object):
    def Next(self):
        raise RR.InvalidOperationException("generator failure")

    def Abort(self):
        pass

    def Close(self):
        pass


class _obj_impl(object):
    def __init__(self):
        self.events = []

    def count(self, n):
        return _count_gen(n, self.events)

    def accumulate(self):
        return _acc_gen()

    def failing(self):
        return _failing_gen()


def _wait(call):
    done = threading.Event()
    res = []

    def h(*args):
        res.append(args)
        done.set()
    call(h)
    assert done.wait(10)
    return res[0]


def test_async_generator_paths():
    obj = _obj_impl()
    server, _, port, _ = start_tcp_server(_robdef, "gen", obj, "experimental.surface_gen.obj")
    client = None
    try:
        client, _ = start_tcp_client()
        c = client.ConnectService(tcp_url(port, "gen"))

        # Async Next to the end; the end is reported as StopIterationException
        g = c.count(3)
        values = []
        while True:
            ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
            if err is not None:
                assert isinstance(err, RR.StopIterationException), err
                break
            values.append(ret)
        assert values == [1.0, 2.0, 3.0]

        # Abort part way: the server generator is aborted and further calls fail
        g = c.count(10)
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert err is None and ret == 1.0
        (err,) = _wait(lambda h: g.AsyncAbort(h, 5))
        assert err is None
        assert "abort" in obj.events
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert isinstance(err, RR.OperationAbortedException), err
        # The error response releases the generator on the server
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert err is not None and not isinstance(err, RR.OperationAbortedException), err

        # Close part way
        g = c.count(10)
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert err is None
        (err,) = _wait(lambda h: g.AsyncClose(h, 5))
        assert err is None
        assert "close" in obj.events
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert isinstance(err, RR.StopIterationException), err

        # A server-side exception reaches the async handler
        g = c.failing()
        ret, err = _wait(lambda h: g.AsyncNext(None, h, 5))
        assert isinstance(err, RR.InvalidOperationException), err

        # Two-way generator
        g = c.accumulate()
        totals = []
        for v in (1.0, 2.5, 4.0):
            ret, err = _wait(lambda h, v=v: g.AsyncNext(v, h, 5))
            assert err is None, err
            totals.append(ret)
        assert totals == [1.0, 3.5, 7.5]
        (err,) = _wait(lambda h: g.AsyncClose(h, 5))
        assert err is None
    finally:
        if client is not None:
            client.Shutdown()
        server.Shutdown()
