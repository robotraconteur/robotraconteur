"""
Check that _rrtyping.pyi matches the Robot Raconteur Python runtime classes it describes.

The generated stubs describe the runtime API without importing it, so a change to the
Python bindings would otherwise leave the stubs silently out of date.
"""

import ast
import inspect
from pathlib import Path

import pytest

from RobotRaconteur import RobotRaconteurPythonDataTypes as _dt
from RobotRaconteur import RobotRaconteurPythonUtil as _util

# cSpell: ignore rrtyping, kwonlyargs

_RRTYPING = Path(__file__).parent.parent / "robotraconteur_typegen" / "_rrtyping.pyi"

# Stub class name -> runtime class
_RUNTIME_CLASSES = {
    "RobotRaconteurStructure": _dt.RobotRaconteurStructure,
    "VarValue": _dt.RobotRaconteurVarValue,
    "EventHook": _dt.EventHook,
    "Callback": _util.CallbackClient,
    "PipeEndpoint": _util.PipeEndpoint,
    "Pipe": _util.Pipe,
    "WireConnection": _util.WireConnection,
    "Wire": _util.Wire,
    "GeneratorClient": _util.GeneratorClient,
    "ArrayMemoryClient": _util.ArrayMemoryClient,
    "MultiDimArrayMemoryClient": _util.MultiDimArrayMemoryClient,
    "PodArrayMemoryClient": _util.PodArrayMemoryClient,
    "NamedArrayMemoryClient": _util.NamedArrayMemoryClient,
    "PodMultiDimArrayMemoryClient": _util.PodMultiDimArrayMemoryClient,
    "NamedMultiDimArrayMemoryClient": _util.NamedMultiDimArrayMemoryClient,
}

# Public runtime members intentionally left out of the stubs, with the reason
_NOT_IN_STUB = {
    "EventHook": {
        "clearObjectHandlers": "Python 2 only (uses im_self)",
    },
    "GeneratorClient": {
        "next": "Python 2 iterator protocol",
    },
}


class _StubMember:
    def __init__(self, name, kind, functions=()):
        self.name = name
        # "method", "property" (read only), or "attribute" (read and write)
        self.kind = kind
        self.functions = list(functions)


def _decorator_names(f):
    names = set()
    for d in f.decorator_list:
        if isinstance(d, ast.Attribute):
            names.add(d.attr)
        elif isinstance(d, ast.Name):
            names.add(d.id)
    return names


def _stub_classes():
    tree = ast.parse(_RRTYPING.read_text(encoding="utf-8"))
    classes = {}
    for node in tree.body:
        if not isinstance(node, ast.ClassDef):
            continue
        members = {}
        # Members inherited from stub base classes
        for base in node.bases:
            if isinstance(base, ast.Name) and base.id in classes:
                members.update(classes[base.id])
        own = {}
        for item in node.body:
            if isinstance(item, ast.FunctionDef):
                decorators = _decorator_names(item)
                if "property" in decorators:
                    own[item.name] = _StubMember(item.name, "property")
                elif "setter" in decorators:
                    own[item.name] = _StubMember(item.name, "attribute")
                else:
                    m = own.get(item.name)
                    if m is None or m.kind != "method":
                        m = _StubMember(item.name, "method")
                        own[item.name] = m
                    m.functions.append(item)
            elif isinstance(item, ast.AnnAssign) and isinstance(item.target, ast.Name):
                own[item.target.id] = _StubMember(item.target.id, "attribute")
        members.update(own)
        classes[node.name] = members
    return classes


_STUB_CLASSES = _stub_classes()


def _stub_params(f):
    """(name, has_default) for the parameters of a stub function, without self"""
    args = f.args
    positional = args.posonlyargs + args.args
    n_defaults = len(args.defaults)
    out = []
    for i, a in enumerate(positional):
        out.append((a.arg, i >= len(positional) - n_defaults))
    for a, d in zip(args.kwonlyargs, args.kw_defaults):
        out.append((a.arg, d is not None))
    return out[1:]


def _runtime_params(func):
    """(name, has_default) for the parameters of a runtime function, without self, or None if it takes *args"""
    sig = inspect.signature(func)
    params = list(sig.parameters.values())[1:]
    if any(p.kind in (p.VAR_POSITIONAL, p.VAR_KEYWORD) for p in params):
        return None
    return [(p.name, p.default is not p.empty) for p in params]


def _runtime_public_members(cls):
    names = set()
    for klass in cls.__mro__:
        if klass is object:
            continue
        for name in vars(klass):
            if not name.startswith("_"):
                names.add(name)
        slots = getattr(klass, "__slots__", ())
        if isinstance(slots, str):
            slots = [slots]
        for name in slots:
            if not name.startswith("_"):
                names.add(name)
    return names


def _runtime_member(cls, name):
    for klass in cls.__mro__:
        if name in vars(klass):
            return vars(klass)[name]
    return None


def test_all_stub_classes_checked():
    assert set(_STUB_CLASSES) == set(_RUNTIME_CLASSES)


@pytest.mark.parametrize("stub_name", sorted(_RUNTIME_CLASSES))
def test_stub_members_exist_at_runtime(stub_name):
    cls = _RUNTIME_CLASSES[stub_name]
    errors = []
    for name, member in sorted(_STUB_CLASSES[stub_name].items()):
        runtime = _runtime_member(cls, name)
        if runtime is None:
            errors.append("%s.%s is in the stub but not on %s" % (stub_name, name, cls.__qualname__))
            continue

        if member.kind == "method":
            if not callable(runtime) or isinstance(runtime, property):
                errors.append("%s.%s is a method in the stub but not callable at runtime" % (stub_name, name))
                continue
            runtime_params = _runtime_params(runtime)
            if runtime_params is None:
                continue  # *args at runtime: any stub signature is accepted
            for f in member.functions:
                stub_params = _stub_params(f)
                if [p[0] for p in stub_params] != [p[0] for p in runtime_params]:
                    errors.append("%s.%s parameters: stub %s, runtime %s" % (
                        stub_name, name, [p[0] for p in stub_params], [p[0] for p in runtime_params]))
                    continue
                for (p_name, stub_default), (_, runtime_default) in zip(stub_params, runtime_params):
                    if stub_default and not runtime_default:
                        errors.append("%s.%s parameter %s is optional in the stub but required at runtime"
                                      % (stub_name, name, p_name))
        else:
            # Methods used as attributes in the stub are not data members
            if isinstance(runtime, property):
                if member.kind == "attribute" and runtime.fset is None:
                    errors.append("%s.%s is assignable in the stub but read only at runtime" % (stub_name, name))
            elif inspect.isfunction(runtime):
                errors.append("%s.%s is a data member in the stub but a method at runtime" % (stub_name, name))
            # Otherwise a slot or class attribute, which is assignable
    assert not errors, "\n".join(errors)


@pytest.mark.parametrize("stub_name", sorted(_RUNTIME_CLASSES))
def test_runtime_members_in_stub(stub_name):
    cls = _RUNTIME_CLASSES[stub_name]
    allowed = _NOT_IN_STUB.get(stub_name, {})
    missing = sorted(n for n in _runtime_public_members(cls) - set(_STUB_CLASSES[stub_name]) if n not in allowed)
    assert not missing, "public members of %s missing from _rrtyping.pyi %s: %s (add them to the stub, or to " \
        "_NOT_IN_STUB with a reason)" % (cls.__qualname__, stub_name, missing)
    stale = sorted(n for n in allowed if n not in _runtime_public_members(cls))
    assert not stale, "_NOT_IN_STUB entries no longer on %s: %s" % (cls.__qualname__, stale)
