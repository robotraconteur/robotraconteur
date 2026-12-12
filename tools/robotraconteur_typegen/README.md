# robotraconteur-typegen

<!-- cSpell: ignore rrtypes, jaxtyping -->

Generate Python type stubs (`.pyi`) from Robot Raconteur service definitions (`.robdef`), for use with static type
checkers such as mypy and Pyright/Pylance.

Robot Raconteur creates its Python types at runtime from the service definitions held by a node or client, so they
cannot be imported. This tool generates stubs that describe them. The stubs are only used by the type checker.

## Installation

```bash
python -m pip install robotraconteur-typegen
```

Requires Python 3.8+ and the `robotraconteur` package 1.4.0 or later. It is used to parse and verify the service
definitions, and the generated stubs use its type stubs, so it must also be installed where the stubs are type checked.

## Usage

```bash
robotraconteur-typegen -o typings -I path/to/robdefs experimental.reynard_the_robot.robdef
```

or `python -m robotraconteur_typegen ...`.

| Option | Description |
|---|---|
| `-o`, `--output` | Output directory |
| `-I`, `--include` | Directory to search for imported service definitions (repeatable) |
| `--package` | Name of the generated stub package (default `rrtypes`) |
| `--jaxtyping` | Annotate fixed size arrays with their shape using [jaxtyping](https://github.com/patrick-kidger/jaxtyping) |

Imported service definitions are found using `-I` and the `ROBOTRACONTEUR_ROBDEF_PATH` environment variable, and
stubs are generated for them too.

Add the output directory to the type checker search path:

* Pyright/Pylance: `stubPath` or `extraPaths` (`python.analysis.extraPaths` in VS Code)
* mypy: `mypy_path` or the `MYPYPATH` environment variable

Import the stubs under `TYPE_CHECKING`, since they do not exist at runtime. Values returned by Robot Raconteur
functions such as `ConnectService()` and `NewStructure()` are untyped and must be annotated:

```python
from __future__ import annotations
from typing import TYPE_CHECKING
from RobotRaconteur.Client import *

if TYPE_CHECKING:
    from rrtypes.experimental.reynard_the_robot import Reynard, ReynardState

c: Reynard = RRN.ConnectService("rr+tcp://localhost:29200?service=reynard")
state: ReynardState | None = c.state.PeekInValue()[0]
```

## Generated types

| Service definition | Stub |
|---|---|
| `object` | `typing.Protocol` with properties, functions, `async_*` overloads, `get_<objref>()` |
| `struct` | class with typed fields |
| `pod`, `namedarray` | `numpy.typing.NDArray[_Name]`, where `_Name` is a `numpy.void` subclass for that type |
| `enum` | `int` (the named values are in the constants) |
| numeric arrays | `numpy.typing.NDArray[...]` (`ArrayLike` for parameters) |
| `{list}`, `{int32}`, `{string}` | `List[T]`, `Dict[int, T]`, `Dict[str, T]` |
| `wire`, `pipe`, `callback`, `event`, generators, `memory` | generic types from the `RobotRaconteur` package stubs |
| constants | `TypedDict` named `Constants`, the type of `RRN.GetConstants()` |

With `--jaxtyping`, fixed size arrays such as `double[6]` and `double[3,3]` are typed with their shape, for example
`jaxtyping.Float64[numpy.typing.NDArray[numpy.float64], '3 3']`, and parameters as
`jaxtyping.Shaped[numpy.typing.ArrayLike, '6']`. Type checkers see `Annotated[NDArray[float64], '3 3']`, so the
dtype is checked as before and the shape is shown on hover; shapes are not checked statically. jaxtyping must be
installed where the stubs are type checked. Numeric arrays with a maximum length (`double[6-]`) and variable numeric
arrays are not changed.

Pods and namedarrays are numpy structured arrays. Each one has its own element type in the stubs, a subclass of
`numpy.void` with the fields in its docstring, so a type checker rejects a `Pose` where a `Vector3` is expected.
These element types only exist in the stubs. Arrays created with `RRN.GetPodDType()` or `RRN.GetNamedArrayDType()`
can be assigned without a cast, but an array with a hand-written `numpy.dtype([...])` needs one. Fields are not
typed, since numpy indexing returns `Any`. With `--jaxtyping`, a single pod or namedarray, which is received as a
one-element array, is typed `jaxtyping.Shaped[Vector3, '1']`. Arrays use their fixed shape (`'4'`), `'_'` for any
length, or `'...'` for a multidimensional array of any shape.

Structures, containers, and `varvalue` may be `None` and are typed as `Optional`.

Functions and their `async_*` versions take positional arguments only, as at runtime. A parameter whose name is not
a valid identifier, or is `handler` or `timeout`, gets a trailing `_` in the stub.

A service definition that is also the parent of another, such as `com.robotraconteur.geometry` and
`com.robotraconteur.geometry.shapes`, is generated as the package `__init__.pyi`.

## Testing

The tests use the service definitions in the Robot Raconteur repository `test/robdef` directory (override with
`ROBOTRACONTEUR_TYPEGEN_TEST_ROBDEF_DIR`), and run mypy and Pyright on the generated stubs if they are installed.
The generated stubs use the type stubs included in the `RobotRaconteur` package, which are tested against the
runtime in the Robot Raconteur repository:

```bash
python -m pip install -e .[test]
python -m pytest
```

## License

Apache 2.0
