import glob
import json
import os
import re
import subprocess
import sys

import pytest

# cSpell: ignore rrtypes, rrdt, jstruct, jobj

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
    assert os.path.isfile(os.path.join(base, "__init__.pyi"))
    for n in range(1, 6):
        assert os.path.isfile(os.path.join(base, "com", "robotraconteur", "testing", "TestService%d.pyi" % n))
    assert os.path.isfile(os.path.join(base, "com", "robotraconteur", "testing", "__init__.pyi"))
    with open(os.path.join(base, "com", "robotraconteur", "testing", "TestService3.pyi")) as f:
        s3 = f.read()
    # TestService3 uses types from TestService1
    assert "import TestService1 as _i_com_robotraconteur_testing_TestService1" in s3
    assert "class teststruct3(_rrdt.RobotRaconteurStructure):" in s3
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


def test_typegen_docstring_quotes():
    # A one-line doc ending in a double quote closed the docstring early ('"""Gripper "open""""')
    import ast
    from robotraconteur_typegen import _docstring
    for doc in ['Gripper "open"', 'a """b"""', 'ends """', 'back\\', 'quote\\"', '"q"\nsecond "line"']:
        src = "def f():\n" + "\n".join(_docstring(doc, "    ")) + "\n"
        tree = ast.parse(src)
        assert ast.get_docstring(tree.body[0]) == doc, src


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


def _rr_package_parent():
    # The directory containing the RobotRaconteur package, whose type stubs the generated stubs use. mypy does
    # not search PYTHONPATH, so it is added to the checker paths
    import importlib.util
    spec = importlib.util.find_spec("RobotRaconteur")
    return os.path.dirname(list(spec.submodule_search_locations)[0])


def _type_check(checker, stub_dir, sample_text, stub_files):
    import ast
    tool = _find_tool(checker)
    if tool is None:
        pytest.skip("%s not installed" % checker)
    for f in stub_files:
        with open(f) as f2:
            ast.parse(f2.read(), f)
    sample = os.path.join(stub_dir, "sample_client.py")
    with open(sample, "w") as f:
        f.write(sample_text)
    env = os.environ.copy()
    rr_dir = _rr_package_parent()
    env["MYPYPATH"] = os.pathsep.join([stub_dir, rr_dir])
    if checker == "mypy":
        cmd = [tool, "--strict", "--no-incremental", "--cache-dir", os.path.join(stub_dir, ".mypy_cache"),
               "--allow-untyped-defs", "--show-column-numbers", "--no-error-summary", "--hide-error-context",
               sample]
    else:
        with open(os.path.join(stub_dir, "pyrightconfig.json"), "w") as f:
            f.write('{"typeCheckingMode": "strict", "stubPath": ".", "extraPaths": [".", %s], '
                    '"reportUnusedVariable": false, "reportUnusedExpression": false, '
                    '"reportMissingModuleSource": false}' % json.dumps(rr_dir))
        cmd = [tool, "--project", stub_dir, sample] + stub_files
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env, cwd=stub_dir)
    out, _ = p.communicate()
    out = out.decode("utf-8", "replace")
    _check_errors(out, sample)


@pytest.mark.parametrize("checker", ["mypy", "pyright"])
def test_typegen_type_check(stub_dir, checker):
    _type_check(checker, stub_dir, _SAMPLE_CLIENT, _generate(stub_dir))


# experimental.typegen_parent is both a module and the parent package of experimental.typegen_parent.child.
# move() has parameters named like the handler and timeout of async_move()
_PARENT_ROBDEF = """\
service experimental.typegen_parent

stdver 0.10

struct parentstruct
    field double a
end

object parentobj
    function double move(double timeout, double handler)
end
"""

_CHILD_ROBDEF = """\
service experimental.typegen_parent.child

stdver 0.10

import experimental.typegen_parent

using experimental.typegen_parent.parentstruct

object childobj
    property parentstruct s
end
"""

_PARENT_SAMPLE_CLIENT = '''\
from __future__ import annotations

import asyncio
from typing import TYPE_CHECKING, Optional

if TYPE_CHECKING:
    from rrtypes.experimental.typegen_parent import parentobj, parentstruct
    from rrtypes.experimental.typegen_parent.child import childobj


def use(c: parentobj, c2: childobj) -> None:
    r: float = c.move(1.0, 2.0)
    fut: asyncio.Future[float] = c.async_move(1.0, 2.0, None, 5.0)
    s: Optional[parentstruct] = c2.s
    if s is not None:
        a: float = s.a


def wrong(c: parentobj) -> None:
    c.move(timeout=1.0, handler=2.0)  # expect-error
'''


def _generate_parent(stub_dir):
    robdef_dir = os.path.join(stub_dir, "robdef")
    os.makedirs(robdef_dir)
    for name, text in (("experimental.typegen_parent", _PARENT_ROBDEF),
                       ("experimental.typegen_parent.child", _CHILD_ROBDEF)):
        with open(os.path.join(robdef_dir, name + ".robdef"), "w") as f:
            f.write(text)
    subprocess.check_call([sys.executable, "-m", "robotraconteur_typegen", "-o", stub_dir, "-I", robdef_dir,
                           os.path.join(robdef_dir, "experimental.typegen_parent.child.robdef")])
    return sorted(os.path.join(root, f) for root, _, files in os.walk(os.path.join(stub_dir, "rrtypes"))
                  for f in files if f.endswith(".pyi"))


def test_typegen_parent_package(stub_dir):
    _generate_parent(stub_dir)
    base = os.path.join(stub_dir, "rrtypes", "experimental")
    assert not os.path.exists(os.path.join(base, "typegen_parent.pyi"))
    with open(os.path.join(base, "typegen_parent", "__init__.pyi")) as f:
        s = f.read()
    assert "class parentobj(_t.Protocol):" in s
    assert "def move(self, timeout_: float, handler_: float, /) -> float:" in s
    assert os.path.isfile(os.path.join(base, "typegen_parent", "child.pyi"))


@pytest.mark.parametrize("checker", ["mypy", "pyright"])
def test_typegen_parent_package_type_check(stub_dir, checker):
    _type_check(checker, stub_dir, _PARENT_SAMPLE_CLIENT, _generate_parent(stub_dir))


# Fixed size arrays are annotated with jaxtyping shapes with --jaxtyping. Arrays with a maximum length and variable
# arrays are not, except arrays of pods and namedarrays, which get an anonymous dimension. Each namedarray has its
# own element type, so vec3 and quat are different types
_JAXTYPING_ROBDEF = """\
service experimental.typegen_jaxtyping

stdver 0.10

namedarray vec3
    field double x
    field double y
    field double z
end

namedarray quat
    field double w
    field double x
    field double y
    field double z
end

struct jstruct
    field double[3,3] K
    field uint8[16] id
    field double[6-] maxlen
    field double[*] anyshape
    field vec3[4] corners
    field vec3 one
    field vec3[] many
    field vec3[*] grid
    field quat orientation
end

object jobj
    property double[6] q
    function double[2] project(double[3] p)
    wire double[6] w [readonly]
end
"""

_JAXTYPING_SAMPLE_CLIENT = '''\
from __future__ import annotations

import asyncio
from typing import TYPE_CHECKING

import numpy as np
import numpy.typing as npt
from jaxtyping import Float64
from RobotRaconteur.Client import RRN

if TYPE_CHECKING:
    from rrtypes.experimental.typegen_jaxtyping import jobj, jstruct, quat, vec3


def use(c: jobj, s: jstruct) -> None:
    q: npt.NDArray[np.float64] = c.q
    q6: Float64[npt.NDArray[np.float64], "6"] = c.q
    c.q = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0]
    c.q = np.zeros(6)
    uv: npt.NDArray[np.float64] = c.project(np.zeros(3))
    fut: asyncio.Future[Float64[npt.NDArray[np.float64], "2"]] = c.async_project([0.0, 0.0, 1.0], None)
    K: npt.NDArray[np.float64] = s.K
    i: npt.NDArray[np.uint8] = s.id
    w, _ = c.w.PeekInValue()
    wv: npt.NDArray[np.float64] = w
    v: vec3 = s.one
    vs: vec3 = s.many
    g: vec3 = s.grid
    o: quat = s.orientation
    void: npt.NDArray[np.void] = s.one
    s.one = np.zeros((1,), dtype=RRN.GetNamedArrayDType("experimental.typegen_jaxtyping.vec3"))


def wrong(c: jobj, s: jstruct) -> None:
    bad: npt.NDArray[np.int32] = c.q  # expect-error
    bad2: npt.NDArray[np.float64] = s.id  # expect-error
    bad3: quat = s.one  # expect-error
    s.orientation = s.many  # expect-error
'''


def _generate_jaxtyping(stub_dir, jaxtyping=True):
    robdef = os.path.join(stub_dir, "experimental.typegen_jaxtyping.robdef")
    with open(robdef, "w") as f:
        f.write(_JAXTYPING_ROBDEF)
    subprocess.check_call([sys.executable, "-m", "robotraconteur_typegen", "-o", stub_dir, robdef]
                          + (["--jaxtyping"] if jaxtyping else []))
    return [os.path.join(stub_dir, "rrtypes", "experimental", "typegen_jaxtyping.pyi")]


def test_typegen_jaxtyping(stub_dir):
    with open(_generate_jaxtyping(stub_dir)[0]) as f:
        s = f.read()
    assert "import jaxtyping as _jt" in s
    assert "K: _jt.Float64[_npt.NDArray[_np.float64], '3 3']" in s
    assert "id: _jt.UInt8[_npt.NDArray[_np.uint8], '16']" in s
    assert "maxlen: _npt.NDArray[_np.float64]" in s
    assert "anyshape: _npt.NDArray[_np.float64]" in s
    assert "corners: _jt.Shaped[_s.vec3, '4']" in s
    assert "one: _jt.Shaped[_s.vec3, '1']" in s
    assert "many: _jt.Shaped[_s.vec3, '_']" in s
    assert "grid: _jt.Shaped[_s.vec3, '...']" in s
    assert ("def project(self, p: _jt.Shaped[_npt.ArrayLike, '3'], /) -> "
            "_jt.Float64[_npt.NDArray[_np.float64], '2']:") in s
    assert "_rr.Wire[_jt.Float64[_npt.NDArray[_np.float64], '6']]" in s


def test_typegen_no_jaxtyping(stub_dir):
    with open(_generate_jaxtyping(stub_dir, jaxtyping=False)[0]) as f:
        s = f.read()
    assert "_jt" not in s
    assert "K: _npt.NDArray[_np.float64]" in s
    assert "class _vec3(_np.void):" in s
    assert "vec3 = _npt.NDArray[_vec3]" in s
    assert "one: _s.vec3" in s
    assert "many: _s.vec3" in s


@pytest.mark.parametrize("checker", ["mypy", "pyright"])
def test_typegen_jaxtyping_type_check(stub_dir, checker):
    pytest.importorskip("jaxtyping")
    _type_check(checker, stub_dir, _JAXTYPING_SAMPLE_CLIENT, _generate_jaxtyping(stub_dir))
