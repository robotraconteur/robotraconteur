# Tests for the RobotRaconteur package type stubs (.pyi). Run with the extra tests against the built Python
# bindings. Skipped if mypy or pyright is not installed.

import importlib.util
import os
import re
import subprocess
import sys

import pytest

# cSpell: ignore stubtest, pyright, pyrightconfig

_ALLOWLIST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stubtest_allowlist.txt")

_SAMPLE_CLIENT = '''\
from __future__ import annotations

import datetime
from typing import Any, List, Optional, Tuple

import RobotRaconteur as RR
from RobotRaconteur.Client import RRN
from RobotRaconteur.RobotRaconteurPythonUtil import GeneratorClient


def connect(url: str) -> None:
    c: Any = RRN.ConnectService(url)
    RRN.DisconnectService(c)
    RRN.RequestTimeout = 10.0
    node_id: RR.NodeID = RRN.NodeID
    s: str = node_id.ToString()
    t: datetime.datetime = RRN.NowUTC()
    ts: RR.TimeSpec = RRN.NowTimeSpec()
    infos: List[RR.ServiceInfo2] = RRN.FindServiceByType("experimental.test.Obj", ["rr+tcp"])
    for info in infos:
        urls: List[str] = info.ConnectionURL
    timer = RRN.CreateTimer(0.1, lambda ev: print(ev.current_expected))
    timer.Start()
    rate = RRN.CreateRate(10)
    rate.Sleep()


def subscribe() -> None:
    f = RR.ServiceSubscriptionFilter()
    f.ServiceNames = ["robot"]
    sub = RRN.SubscribeServiceByType(["experimental.test.Obj"], f)

    def on_connect(s: RR.ServiceSubscription[Any], id: RR.ServiceSubscriptionClientID, client: Any) -> None:
        name: str = id.ServiceName

    sub.ClientConnected += on_connect
    w = sub.SubscribeWire("state")
    ok, value, ts = w.TryGetInValue()
    p = sub.SubscribePipe("packets")
    n: int = p.Available
    sub.Close()


def wire(w: RR.Wire[float], p: RR.Pipe[int]) -> None:
    con = w.Connect()
    v: float = con.InValue
    con.OutValue = 1.0
    ep = p.Connect(-1)
    ep.SendPacket(5)
    packet: int = ep.ReceivePacket()


def service() -> None:
    with RR.ServerNodeSetup("experimental.test", 62222) as node_setup:
        tcp: Optional[RR.TcpTransport] = node_setup.tcp_transport
        ctx: RR.ServerContext = RRN.RegisterService("test", "experimental.test.Obj", object())
        urls: List[str] = ctx.GetCandidateConnectionURLs()
        ep: int = RR.ServerEndpoint.GetCurrentEndpoint()


def exceptions() -> None:
    try:
        pass
    except RR.ConnectionException as e:
        code: int = e.errorcode
    except RR.RobotRaconteurException as e:
        msg: str = e.message


async def futures(w: RR.Wire[float], ep: RR.PipeEndpoint[int], b: RR.PipeBroadcaster[int],
                  gen: GeneratorClient[float, None], gen_void: GeneratorClient[None, int]) -> None:
    # A None handler returns a future of the handler's first parameter type, or None for void
    value, ts = await w.AsyncPeekInValue(None)
    v: float = value
    t: RR.TimeSpec = ts
    packet_number: int = await ep.AsyncSendPacket(5, None)
    await ep.AsyncClose(None)
    await w.AsyncPokeOutValue(1.0, None)
    await b.AsyncSendPacket(1, None)
    con: RR.WireConnection[float] = await w.AsyncConnect(None)
    r: float = await gen.AsyncNext(None, None)
    await gen_void.AsyncNext(1, None)
    await gen.AsyncClose(None)
    c: Any = await RRN.AsyncConnectService("rr+tcp://localhost:2354?service=test", None, None, None, None)
    owner: str = await RRN.AsyncRequestObjectLock(c, 0, None)
    infos: List[RR.ServiceInfo2] = await RRN.AsyncFindServiceByType("experimental.test.Obj", ["rr+tcp"], None)
    await RRN.AsyncDisconnectService(c, None)


def handlers(w: RR.Wire[float], ep: RR.PipeEndpoint[int], gen: GeneratorClient[float, None],
             gen_void: GeneratorClient[None, int]) -> None:
    def peek(v: Tuple[float, RR.TimeSpec] | Tuple[None, None], err: Optional[Exception]) -> None:
        pass

    w.AsyncPeekInValue(peek)
    ep.AsyncSendPacket(5, lambda n, err: None)
    ep.AsyncClose(lambda err: None)
    gen.AsyncNext(None, lambda r, err: None)
    gen_void.AsyncNext(1, lambda err: None)
    RRN.AsyncFindServiceByType("experimental.test.Obj", ["rr+tcp"], lambda infos: None)


def wrong_handlers(w: RR.Wire[float], ep: RR.PipeEndpoint[int], gen: GeneratorClient[float, None]) -> None:
    w.AsyncPeekInValue(lambda v, ts, err: None)  # expect-error
    ep.AsyncClose(lambda v, err: None)  # expect-error
    gen.AsyncNext(None, lambda err: None)  # expect-error


def wrong() -> None:
    RRN.ConnectService(1)  # expect-error
    RRN.RequestTimeout = "10"  # expect-error
    n: str = RRN.NodeName.Bad  # expect-error
    RR.NodeID(5)  # expect-error
    sub = RRN.SubscribeServiceByType(["experimental.test.Obj"])
    sub.ClientConnected += lambda s: None  # expect-error
'''


def _has_module(name):
    return importlib.util.find_spec(name) is not None


def _package_parent():
    spec = importlib.util.find_spec("RobotRaconteur")
    return os.path.dirname(list(spec.submodule_search_locations)[0])


def _find_tool(name):
    for d in os.environ.get("PATH", "").split(os.pathsep):
        p = os.path.join(d, name)
        if os.path.isfile(p) and os.access(p, os.X_OK):
            return p
    return None


def test_stubtest():
    # Compares the stubs with the runtime module: every stub member must exist at runtime with a compatible
    # signature, and every public runtime name must be in the stubs or in the allowlist
    if not _has_module("mypy"):
        pytest.skip("mypy not installed")
    p = subprocess.Popen([sys.executable, "-m", "mypy.stubtest", "RobotRaconteur", "--allowlist", _ALLOWLIST],
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out, _ = p.communicate()
    assert p.returncode == 0, out.decode("utf-8", "replace")


def _check_errors(output, sample_path):
    # Every error must be on an "expect-error" line, and every such line must have an error
    with open(sample_path) as f:
        lines = f.read().split("\n")
    expected = set(i + 1 for i, l in enumerate(lines) if "# expect-error" in l)
    err_lines = set()
    unexpected = []
    for m in re.finditer(r"^\s*(\S.*?):(\d+):(\d+):?\s*(?:-\s*)?error\b(.*)$", output, re.MULTILINE):
        line = int(m.group(2))
        if os.path.basename(m.group(1).strip()) == os.path.basename(sample_path) and line in expected:
            err_lines.add(line)
        else:
            unexpected.append(m.group(0))
    assert not unexpected, "\n".join(unexpected)
    assert err_lines == expected, output


@pytest.mark.parametrize("checker", ["mypy", "pyright"])
def test_type_check(tmp_path, checker):
    pkg_parent = _package_parent()
    sample = str(tmp_path / "sample_client.py")
    with open(sample, "w") as f:
        f.write(_SAMPLE_CLIENT)
    env = os.environ.copy()
    if checker == "mypy":
        if not _has_module("mypy"):
            pytest.skip("mypy not installed")
        env["MYPYPATH"] = pkg_parent
        cmd = [sys.executable, "-m", "mypy", "--strict", "--no-incremental", "--cache-dir", str(tmp_path / ".mypy"),
               "--allow-untyped-defs", "--show-column-numbers", "--no-error-summary", "--hide-error-context",
               "--disable-error-code", "unused-ignore", sample]
    else:
        tool = _find_tool("pyright")
        if tool is None:
            pytest.skip("pyright not installed")
        with open(str(tmp_path / "pyrightconfig.json"), "w") as f:
            f.write('{"typeCheckingMode": "strict", "extraPaths": [%s], "reportUnusedVariable": false, '
                    '"reportMissingModuleSource": false}' % repr(pkg_parent).replace("'", '"'))
        cmd = [tool, "--project", str(tmp_path), sample]
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env, cwd=str(tmp_path))
    out, _ = p.communicate()
    _check_errors(out.decode("utf-8", "replace"), sample)
