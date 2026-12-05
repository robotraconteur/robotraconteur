import glob
import os
import re
import subprocess
import sys

import pytest

# cSpell: ignore rrtypes, rrtyping

# The Robot Raconteur test service definitions, in the repository test directory
_ROBDEF_DIR = os.environ.get("ROBOTRACONTEUR_TYPEGEN_TEST_ROBDEF_DIR") or os.path.abspath(
    os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "test", "robdef"))

_SAMPLE_CLIENT = '''\
from __future__ import annotations

import asyncio
from typing import TYPE_CHECKING, Optional

import numpy as np
import numpy.typing as npt

if TYPE_CHECKING:
    from rrtypes.com.robotraconteur.testing.TestService1 import sub1, testroot, teststruct1, teststruct2
    from rrtypes.com.robotraconteur.testing.TestService2 import baseobj
    from rrtypes.com.robotraconteur.testing.TestService3 import Constants, testroot3, teststruct3


def use_testroot(c: testroot) -> None:
    d: float = c.d1
    c.d2 = [1.0, 2.0]
    a: npt.NDArray[np.float64] = c.d2
    s: Optional[teststruct1] = c.struct1
    if s is not None:
        dat: npt.NDArray[np.float64] = s.dat1
        n: Optional[teststruct2] = s.struct1
        l: Optional[list[Optional[teststruct2]]] = s.lstruct3
    r: float = c.func3(1.0, 2.0)
    fut: asyncio.Future[float] = c.async_func3(1.0, 2.0, None)
    c.async_func3(1.0, 2.0, lambda v, e: None)
    o: sub1 = c.get_o1()
    o4: sub1 = c.get_o4("key")
    def on_ev2(d1: float, s2: Optional[teststruct2]) -> None:
        pass
    c.ev2 += on_ev2
    c.cb3.Function = lambda d1, d2: d1 + d2
    ep = c.p1.Connect(-1)
    ep.SendPacket(np.zeros(3))
    pkt: npt.NDArray[np.float64] = ep.ReceivePacket()
    b: baseobj = c


def use_testroot3(c: testroot3, k: Constants) -> None:
    w = c.w1.Connect()
    v: npt.NDArray[np.int32] = w.InValue
    g = c.gen_func1()
    x: float = g.Next()
    e: int = c.testenum1_prop
    t3: Optional[teststruct3] = c.teststruct3_prop
    s: str = k["strconst"]
    arr: list[int] = k["int32const_array"]


def wrong(c: testroot) -> None:
    bad: str = c.d1  # expect-error
    c.func3("x", 2.0)  # expect-error
    c.not_a_member  # expect-error
'''


def _generate(out_dir):
    subprocess.check_call([sys.executable, "-m", "robotraconteur_typegen", "-o", out_dir, "-I", _ROBDEF_DIR]
                          + sorted(glob.glob(os.path.join(_ROBDEF_DIR, "*.robdef"))))
    return sorted(os.path.join(root, f) for root, _, files in os.walk(os.path.join(out_dir, "rrtypes"))
                  for f in files if f.endswith(".pyi"))


@pytest.fixture
def stub_dir(tmp_path):
    return str(tmp_path)


def test_typegen_generates(stub_dir):
    _generate(stub_dir)
    base = os.path.join(stub_dir, "rrtypes")
    assert os.path.isfile(os.path.join(base, "_rrtyping.pyi"))
    assert os.path.isfile(os.path.join(base, "__init__.pyi"))
    for n in range(1, 6):
        assert os.path.isfile(os.path.join(base, "com", "robotraconteur", "testing", "TestService%d.pyi" % n))
    assert os.path.isfile(os.path.join(base, "com", "robotraconteur", "testing", "__init__.pyi"))
    with open(os.path.join(base, "com", "robotraconteur", "testing", "TestService3.pyi")) as f:
        s3 = f.read()
    # TestService3 uses types from TestService1
    assert "import TestService1 as _i_com_robotraconteur_testing_TestService1" in s3
    assert "class teststruct3(_rr.RobotRaconteurStructure):" in s3
    assert "class testroot3(_t.Protocol):" in s3


def test_typegen_missing_import(stub_dir):
    robdef = os.path.join(stub_dir, "experimental.typegen_missing.robdef")
    with open(robdef, "w") as f:
        f.write("service experimental.typegen_missing\nimport experimental.does_not_exist\n")
    env = os.environ.copy()
    env.pop("ROBOTRACONTEUR_ROBDEF_PATH", None)
    p = subprocess.Popen([sys.executable, "-m", "robotraconteur_typegen", "-o", stub_dir, robdef],
                         stderr=subprocess.PIPE, env=env)
    _, err = p.communicate()
    assert p.returncode == 1
    assert b"experimental.does_not_exist" in err


def _find_tool(name):
    for d in os.environ.get("PATH", "").split(os.pathsep):
        p = os.path.join(d, name)
        if os.path.isfile(p) and os.access(p, os.X_OK):
            return p
    return None


def _check_errors(output, sample_path):
    # Every error must be on an "expect-error" line, and every such line must have an error
    with open(sample_path) as f:
        lines = f.read().split("\n")
    expected = set(i + 1 for i, l in enumerate(lines) if "# expect-error" in l)
    err_lines = set()
    unexpected = []
    assert "usage:" not in output, output
    for m in re.finditer(r"^\s*(\S.*?):(\d+):(\d+):?\s*(?:-\s*)?error\b(.*)$", output, re.MULTILINE):
        line = int(m.group(2))
        if os.path.basename(m.group(1).strip()) == os.path.basename(sample_path) and line in expected:
            err_lines.add(line)
        else:
            unexpected.append(m.group(0))
    assert not unexpected, "\n".join(unexpected)
    assert err_lines == expected, output


@pytest.mark.parametrize("checker", ["mypy", "pyright"])
def test_typegen_type_check(stub_dir, checker):
    import ast
    tool = _find_tool(checker)
    if tool is None:
        pytest.skip("%s not installed" % checker)
    for f in _generate(stub_dir):
        with open(f) as f2:
            ast.parse(f2.read(), f)
    sample = os.path.join(stub_dir, "sample_client.py")
    with open(sample, "w") as f:
        f.write(_SAMPLE_CLIENT)
    env = os.environ.copy()
    env["MYPYPATH"] = stub_dir
    if checker == "mypy":
        cmd = [tool, "--strict", "--no-incremental", "--cache-dir", os.path.join(stub_dir, ".mypy_cache"),
               "--allow-untyped-defs", "--show-column-numbers", "--no-error-summary", "--hide-error-context",
               sample]
    else:
        with open(os.path.join(stub_dir, "pyrightconfig.json"), "w") as f:
            f.write('{"typeCheckingMode": "strict", "stubPath": ".", "extraPaths": ["."], '
                    '"reportUnusedVariable": false, "reportUnusedExpression": false, '
                    '"reportMissingModuleSource": false}')
        cmd = [tool, "--project", stub_dir, sample] + _generate(stub_dir)
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env, cwd=stub_dir)
    out, _ = p.communicate()
    out = out.decode("utf-8", "replace")
    _check_errors(out, sample)
