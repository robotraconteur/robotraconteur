# Copyright 2011-2026 Wason Technology, LLC
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#    http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""
Generate Python type stubs (``.pyi``) from Robot Raconteur service definitions.

Robot Raconteur Python types are created at runtime from the service definition
held by a node or client, so they can not be imported. This tool generates
stub files describing them, for use by static type checkers (mypy, Pyright/Pylance).
The stubs are only for type checking; import them under ``typing.TYPE_CHECKING``
and annotate the values returned by Robot Raconteur::

    from typing import TYPE_CHECKING
    if TYPE_CHECKING:
        from rrtypes.experimental.reynard_the_robot import Reynard, ReynardState

    c = RRN.ConnectService(url)  # type: Reynard
    state = c.state  # typed as ReynardState

Usage::

    robotraconteur-typegen -o out_dir [-I robdef_dir]... [--package rrtypes] file.robdef...

Imported service definitions are located using ``-I`` and the
``ROBOTRACONTEUR_ROBDEF_PATH`` environment variable, and stubs are also
generated for them.

Also available as ``python -m robotraconteur_typegen``. Requires Python 3.8+.
"""

import argparse
import keyword
import os
import re
import sys

from RobotRaconteur import RobotRaconteurPython as _RR

__version__ = "0.1.0"

# cSpell: ignore jaxtyping, rrtypes, rrdt, objref, namedarray, varvalue, varobject, ndarray, csingle, cdouble, typegen


class TypeGenError(Exception):
    pass


_NUMPY_DTYPES = {
    _RR.DataTypes_double_t: "float64",
    _RR.DataTypes_single_t: "float32",
    _RR.DataTypes_int8_t: "int8",
    _RR.DataTypes_uint8_t: "uint8",
    _RR.DataTypes_int16_t: "int16",
    _RR.DataTypes_uint16_t: "uint16",
    _RR.DataTypes_int32_t: "int32",
    _RR.DataTypes_uint32_t: "uint32",
    _RR.DataTypes_int64_t: "int64",
    _RR.DataTypes_uint64_t: "uint64",
    _RR.DataTypes_cdouble_t: "complex128",
    _RR.DataTypes_csingle_t: "complex64",
    # bool arrays are numpy.uint8 (RobotRaconteurPythonDataTypes.bool_dtype)
    _RR.DataTypes_bool_t: "uint8",
}

# jaxtyping array annotations for the numpy dtypes, used for fixed size arrays with --jaxtyping
_JAXTYPING_DTYPES = {
    "float64": "Float64",
    "float32": "Float32",
    "int8": "Int8",
    "uint8": "UInt8",
    "int16": "Int16",
    "uint16": "UInt16",
    "int32": "Int32",
    "uint32": "UInt32",
    "int64": "Int64",
    "uint64": "UInt64",
    "complex128": "Complex128",
    "complex64": "Complex64",
}

_PY_SCALARS = {
    _RR.DataTypes_double_t: "float",
    _RR.DataTypes_single_t: "float",
    _RR.DataTypes_int8_t: "int",
    _RR.DataTypes_uint8_t: "int",
    _RR.DataTypes_int16_t: "int",
    _RR.DataTypes_uint16_t: "int",
    _RR.DataTypes_int32_t: "int",
    _RR.DataTypes_uint32_t: "int",
    _RR.DataTypes_int64_t: "int",
    _RR.DataTypes_uint64_t: "int",
    _RR.DataTypes_cdouble_t: "complex",
    _RR.DataTypes_csingle_t: "complex",
    _RR.DataTypes_bool_t: "bool",
}

# Imports used by the generated stubs, as (alias, import line). Aliases are prefixed to avoid colliding with
# service definition names. Only the imports a stub uses are written.
_PRELUDE = (
    ("_asyncio", "import asyncio as _asyncio"),
    ("_t", "import typing as _t"),
    ("_np", "import numpy as _np"),
    ("_npt", "import numpy.typing as _npt"),
    ("_jt", "import jaxtyping as _jt"),
    # The RobotRaconteur package type stubs, for the member, structure, and event classes
    ("_rr", "from RobotRaconteur import RobotRaconteurPythonUtil as _rr"),
    ("_rrdt", "from RobotRaconteur import RobotRaconteurPythonDataTypes as _rrdt"),
)


_MEMBER_CASTS = ("ToProperty", "ToFunction", "ToObjRef", "ToEvent", "ToPipe", "ToCallback", "ToWire", "ToMemory")


def _members(entry):
    """Members of a service entry, cast to their concrete definition types"""
    out = []
    for m in entry.Members:
        for cast in _MEMBER_CASTS:
            m2 = getattr(_RR.MemberDefinitionUtil, cast)(m)
            if m2 is not None:
                out.append(m2)
                break
        else:
            raise TypeGenError("Unknown member type for %s.%s" % (entry.Name, m.Name))
    return out


def _is_identifier(name):
    if keyword.iskeyword(name) or name in ("None", "True", "False", "print", "exec"):
        return False
    if not name or not (name[0].isalpha() or name[0] == '_'):
        return False
    return all(c.isalnum() or c == '_' for c in name)


def _docstring(doc, indent):
    doc = (doc or "").strip()
    if not doc:
        return []
    # Escape every double quote: a doc ending in one would otherwise close the docstring early
    doc = doc.replace("\\", "\\\\").replace('"', '\\"')
    lines = doc.split("\n")
    out = [indent + '"""' + lines[0]]
    for l in lines[1:]:
        out.append((indent + l).rstrip())
    if len(lines) == 1:
        out[0] += '"""'
    else:
        out.append(indent + '"""')
    return out


def find_robdef_file(name, include_dirs):
    if os.path.isfile(name):
        return name
    if os.path.isfile(name + ".robdef"):
        return name + ".robdef"
    dirs = list(include_dirs)
    p = os.getenv("ROBOTRACONTEUR_ROBDEF_PATH", None)
    if p:
        dirs.extend(p2.strip() for p2 in p.split(os.pathsep) if p2.strip())
    for d in dirs:
        for n in (name, name + ".robdef"):
            f = os.path.join(d, n)
            if os.path.isfile(f):
                return f
    return None


def _parse_robdef(f_name):
    with open(f_name, 'r', encoding='utf-8-sig') as f:
        text = f.read()
    d = _RR.ServiceDefinition()
    d.FromString(text)
    return d, text


def load_service_definitions(robdef_files, include_dirs=()):
    """
    Load service definitions and everything they import.

    :return: dict of service definition name to ``ServiceDefinition``
    """
    defs = {}
    texts = {}
    pending = []
    for name in robdef_files:
        f = find_robdef_file(name, include_dirs)
        if f is None:
            raise TypeGenError("Service definition file %s not found" % name)
        d, text = _parse_robdef(f)
        defs[d.Name] = d
        texts[d.Name] = text
        pending.extend(d.Imports)
    while pending:
        imp = pending.pop()
        if imp in defs:
            continue
        f = find_robdef_file(imp, include_dirs)
        if f is None:
            raise TypeGenError("Imported service definition %s not found. Add its directory with -I or "
                               "ROBOTRACONTEUR_ROBDEF_PATH" % imp)
        d, text = _parse_robdef(f)
        if d.Name != imp:
            raise TypeGenError("Service definition file %s contains %s, expected %s" % (f, d.Name, imp))
        defs[d.Name] = d
        texts[d.Name] = text
        pending.extend(d.Imports)

    # Verify the definitions the same way a node does
    node = _RR.RobotRaconteurNode()
    node.Init()
    try:
        node.RegisterServiceTypes([texts[k] for k in sorted(texts.keys())])
    except Exception as e:
        raise TypeGenError("Invalid service definitions: %s" % e)
    finally:
        node.Shutdown()
    return defs


class _ServiceStubGen(object):
    def __init__(self, defs, d, package, jaxtyping=False):
        self.defs = defs
        self.d = d
        self.package = package
        self.jaxtyping = jaxtyping
        self.imports = {}
        self.local = {}
        for kind, entries in (("struct", d.Structures), ("pod", d.Pods), ("namedarray", d.NamedArrays),
                              ("object", d.Objects)):
            for e in entries:
                self.local[e.Name] = kind
        for e in d.Enums:
            self.local[e.Name] = "enum"
        self.using = dict((u.UnqualifiedName, u.QualifiedName) for u in d.Using)

    # Type resolution

    def _entry_kind(self, def_name, name):
        d = self.defs.get(def_name)
        if d is None:
            raise TypeGenError("Service definition %s not loaded (referenced from %s)" % (def_name, self.d.Name))
        for kind, entries in (("struct", d.Structures), ("pod", d.Pods), ("namedarray", d.NamedArrays),
                              ("object", d.Objects), ("enum", d.Enums)):
            for e in entries:
                if e.Name == name:
                    return kind
        raise TypeGenError("Type %s.%s not found" % (def_name, name))

    def _resolve(self, type_name):
        """Returns (kind, python reference) for a named type"""
        if '.' not in type_name:
            if type_name in self.local:
                # Through the self import, so struct fields can not shadow type names in class bodies
                return self.local[type_name], "_s." + type_name
            if type_name in self.using:
                type_name = self.using[type_name]
            else:
                raise TypeGenError("Unknown type %s in %s" % (type_name, self.d.Name))
        def_name, name = type_name.rsplit('.', 1)
        if def_name == self.d.Name:
            return self._entry_kind(def_name, name), "_s." + name
        kind = self._entry_kind(def_name, name)
        alias = self.imports.get(def_name)
        if alias is None:
            alias = "_i_" + def_name.replace('.', '_')
            self.imports[def_name] = alias
        return kind, "%s.%s" % (alias, name)

    def value_type(self, t, param=False):
        """Python type for a TypeDefinition. ``param`` selects the more permissive input types"""
        rr_type = t.Type
        array = t.ArrayType != _RR.DataTypes_ArrayTypes_none
        nullable = False
        if rr_type == _RR.DataTypes_void_t:
            return "None"
        if rr_type in _PY_SCALARS:
            if array:
                base = "_npt.ArrayLike" if param else "_npt.NDArray[_np.%s]" % _NUMPY_DTYPES[rr_type]
                shape = self._fixed_shape(t)
                if shape is not None:
                    # Fixed size arrays such as double[6] and double[3,3]: jaxtyping adds the shape. Static type
                    # checkers see Annotated[base, shape], so the dtype is still checked
                    jt = "Shaped" if param else _JAXTYPING_DTYPES[_NUMPY_DTYPES[rr_type]]
                    base = "_jt.%s[%s, '%s']" % (jt, base, shape)
            else:
                base = _PY_SCALARS[rr_type]
        elif rr_type == _RR.DataTypes_string_t:
            base = "str"
        elif rr_type == _RR.DataTypes_varvalue_t:
            base = "_rrdt.VarValue"
            nullable = True
        elif rr_type == _RR.DataTypes_varobject_t:
            base = "_t.Any"
        elif rr_type == _RR.DataTypes_namedtype_t:
            kind, ref = self._resolve(t.TypeString)
            if kind == "struct":
                base = ref
                nullable = True
            elif kind in ("pod", "namedarray"):
                base = ref
                if self.jaxtyping:
                    # A single pod or namedarray is received as a one element array
                    if not array:
                        shape = "1"
                    elif t.ArrayType == _RR.DataTypes_ArrayTypes_multidimarray and not list(t.ArrayLength):
                        shape = "..."
                    else:
                        shape = self._fixed_shape(t) or "_"
                    base = "_jt.Shaped[%s, '%s']" % (ref, shape)
            elif kind == "enum":
                base = ref
            else:
                base = ref
        else:
            base = "_t.Any"

        c = t.ContainerType
        if c == _RR.DataTypes_ContainerTypes_list:
            base = "_t.List[%s]" % self._opt(base, nullable)
            nullable = True
        elif c == _RR.DataTypes_ContainerTypes_map_int32:
            base = "_t.Dict[int, %s]" % self._opt(base, nullable)
            nullable = True
        elif c == _RR.DataTypes_ContainerTypes_map_string:
            base = "_t.Dict[str, %s]" % self._opt(base, nullable)
            nullable = True
        return self._opt(base, nullable)

    def _fixed_shape(self, t):
        """jaxtyping shape string for a fixed size array, such as "6" or "3 3", if enabled. Arrays with a maximum
        length (double[6-]) and variable arrays have no fixed shape"""
        if not self.jaxtyping or t.ArrayVarLength:
            return None
        dims = list(t.ArrayLength)
        if not dims or any(d <= 0 for d in dims):
            return None
        return " ".join(str(d) for d in dims)

    @staticmethod
    def _opt(base, nullable):
        if nullable and base not in ("_t.Any", "None"):
            return "_t.Optional[%s]" % base
        return base

    def generator_types(self, f):
        r = "None"
        p = "None"
        if f.ReturnType.Type != _RR.DataTypes_void_t:
            rt = f.ReturnType.Clone()
            if rt.ContainerType == _RR.DataTypes_ContainerTypes_generator:
                rt.RemoveContainers()
            r = self.value_type(rt)
        for a in f.Parameters:
            if a.ContainerType == _RR.DataTypes_ContainerTypes_generator:
                at = a.Clone()
                at.RemoveContainers()
                p = self.value_type(at, param=True)
        return r, p

    def params(self, params, skip_generator=False):
        """
        Parameters of a function. Functions are called with positional arguments only at runtime, so the names
        are not part of the API: rename any that are not identifiers or that collide with ``self`` or the
        ``handler`` and ``timeout`` parameters of the ``async_`` function
        """
        out = []
        used = set(("self", "handler", "timeout"))
        for p in params:
            if skip_generator and p.ContainerType == _RR.DataTypes_ContainerTypes_generator:
                continue
            n = p.Name
            while not _is_identifier(n) or n in used:
                n += "_"
            used.add(n)
            out.append("%s: %s" % (n, self.value_type(p, param=True)))
        return out

    # Generation

    def gen(self):
        body = []
        d = self.d
        body.extend(_docstring(d.DocString, ""))

        for e in d.Enums:
            body.append("")
            body.append("# enum %s. Values are plain int at runtime; the named values are in the constants" % e.Name)
            body.append("%s = int" % e.Name)

        for kind, entries, dtype_func in (("pod", d.Pods, "GetPodDType"),
                                          ("namedarray", d.NamedArrays, "GetNamedArrayDType")):
            for e in entries:
                body.extend(self._element_type(kind, e, dtype_func))

        for e in d.Structures:
            body.append("")
            body.append("")
            body.append("class %s(_rrdt.RobotRaconteurStructure):" % e.Name)
            doc = _docstring(e.DocString, "    ")
            if not doc:
                doc = ['    """Structure %s.%s. Create with RRN.NewStructure("%s.%s")"""'
                       % (d.Name, e.Name, d.Name, e.Name)]
            body.extend(doc)
            for m in _members(e):
                n = m.Name if _is_identifier(m.Name) else None
                if n is None:
                    body.append("    # field %s is not a valid Python identifier; use getattr()" % m.Name)
                    continue
                body.append("    %s: %s" % (n, self.value_type(m.Type)))
                body.extend(_docstring(m.DocString, "    "))
            body.append("    def __init__(self) -> None: ...")

        for e in d.Objects:
            body.append("")
            body.append("")
            body.extend(self.gen_object(e))

        body.append("")
        body.append("")
        body.extend(self.gen_constants())

        body_text = "\n".join(body)

        def used(alias):
            return re.search(r"\b%s\." % re.escape(alias), body_text) is not None

        head = ["# Generated by robotraconteur-typegen from service definition %s. Do not edit." % d.Name]
        for alias, line in _PRELUDE:
            if used(alias):
                head.append(line % {"package": self.package})
        mod = d.Name.split('.')
        if used("_s"):
            head.append("from %s%s import %s as _s" % (self.package, "".join("." + m for m in mod[:-1]), mod[-1]))
        for def_name in sorted(self.imports.keys()):
            mod = def_name.split('.')
            head.append("from %s%s import %s as %s" % (
                self.package, "".join("." + m for m in mod[:-1]), mod[-1], self.imports[def_name]))
        return "\n".join(head + body) + "\n"

    def _element_type(self, kind, e, dtype_func):
        """A pod or namedarray is a numpy structured array. Each gets its own element type, a subclass of numpy.void
        that only exists in the stubs, so the type checker tells the types apart, for example a Pose from a Vector3.
        Arrays created with RRN.GetPodDType() or RRN.GetNamedArrayDType() have dtype[Any] and need no cast"""
        fields = []
        for m in e.Members:
            p = _RR.MemberDefinitionUtil.ToProperty(m)
            fields.append("%s: %s" % (p.Name, p.Type.ToString().rsplit(' ', 1)[0]))
        out = ["", "", "class _%s(_np.void):" % e.Name]
        doc = "%s %s.%s element (RRN.%s(\"%s.%s\")). Fields: %s" % (
            kind, self.d.Name, e.Name, dtype_func, self.d.Name, e.Name, ", ".join(fields))
        if e.DocString:
            doc = e.DocString.strip() + "\n\n" + doc
        out.extend(_docstring(doc, "    "))
        out.append("")
        out.append("")
        out.append("# %s %s: numpy structured array of _%s" % (kind, e.Name, e.Name))
        out.append("%s = _npt.NDArray[_%s]" % (e.Name, e.Name))
        return out

    def _async_overloads(self, name, params, ret, positional_only=False):
        """
        Overloads for the async_ functions: handler None returns a future, otherwise None. ``positional_only``
        is for functions, which take ``*args`` at runtime
        """
        p = "".join(", " + x for x in params)
        end = ", /" if positional_only else ""
        if ret == "None":
            cb = "_t.Callable[[_t.Optional[Exception]], None]"
        else:
            cb = "_t.Callable[[%s, _t.Optional[Exception]], None]" % self._opt(ret, ret != "_t.Any")
        return [
            "    @_t.overload",
            "    def %s(self%s, handler: None, timeout: float = ...%s) -> \"_asyncio.Future[%s]\": ..."
            % (name, p, end, ret),
            "    @_t.overload",
            "    def %s(self%s, handler: %s, timeout: float = ...%s) -> None: ..." % (name, p, cb, end),
        ]

    def gen_object(self, e):
        d = self.d
        out = ["class %s(_t.Protocol):" % e.Name]
        doc = _docstring(e.DocString, "    ")
        if not doc:
            doc = ['    """Object %s.%s. Annotate the stub returned by RobotRaconteur, e.g. '
                   '``c: %s = RRN.ConnectService(url)``"""' % (d.Name, e.Name, e.Name)]
        out.extend(doc)
        for m in _members(e):
            if not _is_identifier(m.Name):
                out.append("    # member %s is not a valid Python identifier" % m.Name)
                continue
            n = m.Name
            mdoc = _docstring(m.DocString, "        ")
            if isinstance(m, _RR.PropertyDefinition):
                t = self.value_type(m.Type)
                out.append("    @property")
                out.append("    def %s(self) -> %s:" % (n, t))
                out.extend(mdoc)
                out.append("        ...")
                if "readonly" not in m.Modifiers:
                    out.append("    @%s.setter" % n)
                    out.append("    def %s(self, value: %s) -> None: ..." % (n, self.value_type(m.Type, param=True)))
                out.extend(self._async_overloads("async_get_" + n, [], t))
                if "readonly" not in m.Modifiers:
                    out.extend(self._async_overloads("async_set_" + n,
                                                     ["value: " + self.value_type(m.Type, param=True)], "None"))
            elif isinstance(m, _RR.FunctionDefinition):
                if m.IsGenerator():
                    r, p = self.generator_types(m)
                    ret = "_rr.GeneratorClient[%s, %s]" % (r, p)
                    params = self.params(m.Parameters, skip_generator=True)
                else:
                    ret = self.value_type(m.ReturnType)
                    params = self.params(m.Parameters)
                # Positional only: the runtime function takes *args
                out.append("    def %s(self%s, /) -> %s:" % (n, "".join(", " + x for x in params), ret))
                out.extend(mdoc)
                out.append("        ...")
                out.extend(self._async_overloads("async_" + n, params, ret, positional_only=True))
            elif isinstance(m, _RR.EventDefinition):
                f = "_t.Callable[[%s], None]" % ", ".join(self.value_type(p) for p in m.Parameters)
                out.append("    %s: _rrdt.EventHook[%s]" % (n, f))
                out.extend(_docstring(m.DocString, "    "))
            elif isinstance(m, _RR.CallbackDefinition):
                f = "_t.Callable[[%s], %s]" % (", ".join(self.value_type(p) for p in m.Parameters),
                                               self.value_type(m.ReturnType, param=True))
                out.append("    @property")
                out.append("    def %s(self) -> _rr.CallbackClient[%s]:" % (n, f))
                out.extend(mdoc)
                out.append("        ...")
            elif isinstance(m, _RR.ObjRefDefinition):
                if m.ObjectType == "varobject":
                    t = "_t.Any"
                else:
                    kind, t = self._resolve(m.ObjectType)
                    if kind != "object":
                        raise TypeGenError("objref %s.%s does not refer to an object" % (e.Name, n))
                indexed = (m.ArrayType != _RR.DataTypes_ArrayTypes_none
                           or m.ContainerType != _RR.DataTypes_ContainerTypes_none)
                if indexed:
                    idx = "str" if m.ContainerType == _RR.DataTypes_ContainerTypes_map_string else "int"
                    params = ["index: " + idx]
                else:
                    params = []
                out.append("    def get_%s(self%s) -> %s:" % (n, "".join(", " + x for x in params), t))
                out.extend(mdoc)
                out.append("        ...")
                out.extend(self._async_overloads("async_get_" + n, params, t))
            elif isinstance(m, _RR.PipeDefinition):
                out.append("    @property")
                out.append("    def %s(self) -> _rr.Pipe[%s]:" % (n, self.value_type(m.Type)))
                out.extend(mdoc)
                out.append("        ...")
            elif isinstance(m, _RR.WireDefinition):
                out.append("    @property")
                out.append("    def %s(self) -> _rr.Wire[%s]:" % (n, self.value_type(m.Type)))
                out.extend(mdoc)
                out.append("        ...")
            elif isinstance(m, _RR.MemoryDefinition):
                multi = m.Type.ArrayType == _RR.DataTypes_ArrayTypes_multidimarray
                prefix = ""
                if m.Type.Type == _RR.DataTypes_namedtype_t:
                    kind, _ = self._resolve(m.Type.TypeString)
                    prefix = "Pod" if kind == "pod" else "Named"
                cls = "_rr.%s%sMemoryClient" % (prefix, "MultiDimArray" if multi else "Array")
                out.append("    @property")
                out.append("    def %s(self) -> %s:" % (n, cls))
                out.extend(mdoc)
                out.append("        ...")
        if len(out) == 1 + len(doc):
            out.append("    ...")
        return out

    def _constant_type(self, c):
        t = c.Type
        if t.Type == _RR.DataTypes_string_t:
            return "str"
        if t.Type in _PY_SCALARS:
            base = "float" if t.Type in (_RR.DataTypes_double_t, _RR.DataTypes_single_t) else "int"
            if t.ArrayType != _RR.DataTypes_ArrayTypes_none:
                return "_t.List[%s]" % base
            return base
        return "_t.Dict[str, _t.Any]"

    def gen_constants(self):
        """TypedDict describing the dict returned by RRN.GetConstants() for this service definition"""
        d = self.d
        name = "Constants"
        while name in self.local:
            name += "_"
        fields = []
        for c in d.Constants:
            fields.append((c.Name, self._constant_type(c)))
        for e in d.Enums:
            fields.append((e.Name, "_t.Dict[str, int]"))
        for e in list(d.NamedArrays) + list(d.Pods) + list(d.Structures) + list(d.Objects):
            if len(e.Constants) > 0:
                fields.append((e.Name, "_t.Dict[str, _t.Any]"))
        out = ['# Type of RRN.GetConstants("%s")' % d.Name,
               "%s = _t.TypedDict(\"%s\", {" % (name, name)]
        for k, v in fields:
            out.append("    \"%s\": %s," % (k, v))
        out.append("})")
        return out


def generate_stubs(defs, out_dir, package="rrtypes", jaxtyping=False):
    """
    Generate stubs for the loaded service definitions.

    :param defs: dict returned by :func:`load_service_definitions`
    :param jaxtyping: annotate fixed size arrays with their shape using jaxtyping
    :return: list of written files
    """
    if not all(_is_identifier(p) for p in package.split('.')):
        raise TypeGenError("Invalid package name %s" % package)
    written = []
    out_dir = os.path.abspath(out_dir)
    pkg_dir = os.path.join(out_dir, *package.split('.'))

    def write(path, text):
        dir_ = os.path.dirname(path)
        if not os.path.isdir(dir_):
            os.makedirs(dir_)
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)
        written.append(path)

    files = {}
    for name in sorted(defs.keys()):
        parts = name.split('.')
        for p in parts:
            if not _is_identifier(p):
                raise TypeGenError("Service definition name %s is not a valid Python module path" % name)
        gen = _ServiceStubGen(defs, defs[name], package, jaxtyping)
        # A definition that is also the parent of another definition, such as com.robotraconteur.geometry and
        # com.robotraconteur.geometry.shapes, is a package. Its stub is the package __init__.pyi, since a package
        # directory hides a module of the same name
        if any(n2.startswith(name + ".") for n2 in defs):
            files[os.path.join(pkg_dir, *parts + ["__init__.pyi"])] = gen.gen()
        else:
            files[os.path.join(pkg_dir, *parts) + ".pyi"] = gen.gen()

    # Package __init__.pyi files for every directory, including the package parents
    init_dirs = set()
    for f in list(files.keys()):
        dir_ = os.path.dirname(f)
        while len(dir_) >= len(out_dir) and os.path.normpath(dir_) != os.path.normpath(out_dir):
            init_dirs.add(dir_)
            dir_ = os.path.dirname(dir_)
    for dir_ in init_dirs:
        init = os.path.join(dir_, "__init__.pyi")
        if init not in files:
            files[init] = ""

    for path in sorted(files.keys()):
        write(path, files[path])
    return written


def main(argv=None):
    parser = argparse.ArgumentParser(prog="robotraconteur-typegen",
                                     description="Generate Python type stubs (.pyi) from Robot Raconteur "
                                     "service definitions")
    parser.add_argument("robdef", nargs="+", help="service definition files or names")
    parser.add_argument("-o", "--output", required=True, help="output directory (add it to the type checker path)")
    parser.add_argument("-I", "--include", action="append", default=[],
                        help="directory to search for imported service definitions")
    parser.add_argument("--package", default="rrtypes", help="name of the generated stub package (default rrtypes)")
    parser.add_argument("--jaxtyping", action="store_true",
                        help="annotate fixed size arrays with their shape using jaxtyping (requires jaxtyping "
                        "where the stubs are type checked)")
    args = parser.parse_args(argv)
    try:
        defs = load_service_definitions(args.robdef, args.include)
        written = generate_stubs(defs, args.output, args.package, args.jaxtyping)
    except TypeGenError as e:
        print("error: %s" % e, file=sys.stderr)
        return 1
    for w in written:
        print(w)
    return 0
