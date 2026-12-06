"""The UR5e work cell model for the Qt Quick 3D view: loads the scene (a glTF binary made by tesseract_robotics_viewer)
and computes the pose of each mesh from the robot joint angles.

The scene layout: link nodes, "jointparent" nodes with the fixed joint origin, and joint nodes with
extras.tesseract_joint = {name, axis, type} (1, 2 revolute or continuous, 3 prismatic). Mesh nodes are leaves with
translation, rotation and scale. The scene is Z up, in meters.

Each mesh is drawn by a Model in main.qml with a CellGeometry (a QQuick3DGeometry) and a CellPart that holds its
pose. The poses are computed here instead of rebuilding the node tree in QML.
"""

import json
import struct

import numpy as np
import general_robotics_toolbox as rox
from PySide6.QtCore import Property, QByteArray, QObject, Signal
from PySide6.QtGui import QColor, QQuaternion, QVector3D
from PySide6.QtQml import QmlElement
from PySide6.QtQuick3D import QQuick3DGeometry

QML_IMPORT_NAME = "MiniTrainingSim"
QML_IMPORT_MAJOR_VERSION = 1

_COMPONENT_TYPES = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
_TYPE_SIZES = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}

# Mesh data for CellGeometry, by mesh number: (vertices: float32 [n, 6] position and normal, indices: uint32 [m],
# bounds min [3], bounds max [3])
_meshes = []


def _read_glb(path):
    with open(path, "rb") as f:
        data = f.read()
    magic, _version, length = struct.unpack_from("<4sII", data, 0)
    if magic != b"glTF":
        raise ValueError(f"{path} is not a glTF binary file")
    gltf, binary = None, b""
    offset = 12
    while offset < length:
        chunk_length, chunk_type = struct.unpack_from("<II", data, offset)
        chunk = data[offset + 8:offset + 8 + chunk_length]
        if chunk_type == 0x4E4F534A:     # JSON
            gltf = json.loads(chunk)
        elif chunk_type == 0x004E4942:   # BIN
            binary = chunk
        offset += 8 + chunk_length

    def accessor(index):
        a = gltf["accessors"][index]
        view = gltf["bufferViews"][a["bufferView"]]
        dtype = np.dtype(_COMPONENT_TYPES[a["componentType"]])
        n = _TYPE_SIZES[a["type"]]
        if view.get("byteStride", n * dtype.itemsize) != n * dtype.itemsize:
            raise ValueError("interleaved glTF buffers are not supported")
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        values = np.frombuffer(binary, dtype, a["count"] * n, start)
        return values.reshape(a["count"], n) if n > 1 else values

    return gltf, accessor


def _vertex_normals(positions, triangles):
    """Area-weighted vertex normals (the scene's meshes have none)"""
    p = positions[triangles]
    face = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    normals = np.zeros_like(positions)
    for k in range(3):
        np.add.at(normals, triangles[:, k], face)
    length = np.linalg.norm(normals, axis=1, keepdims=True)
    return normals / np.where(length > 0, length, 1.0)


def _srgb(linear):
    """glTF colors are linear; QML colors are sRGB"""
    c = np.clip(np.asarray(linear[:3], dtype=np.float64), 0.0, 1.0)
    s = np.where(c <= 0.0031308, 12.92 * c, 1.055 * c ** (1 / 2.4) - 0.055)
    return QColor.fromRgbF(*[float(v) for v in s])


def _quat_xyzw_to_R(q):
    x, y, z, w = q
    return rox.q2R([w, x, y, z])


def _qt_pose(T):
    q = rox.R2q(T[:3, :3])
    return QVector3D(*[float(v) for v in T[:3, 3]]), QQuaternion(*[float(v) for v in q])


class CellPart(QObject):
    """One mesh of the scene: which mesh, its color and scale, and its pose in the Z-up world"""
    poseChanged = Signal()

    def __init__(self, mesh, color, scale, parent=None):
        super().__init__(parent)
        self._mesh = mesh
        self._color = color
        self._scale = scale
        self._position = QVector3D()
        self._rotation = QQuaternion()

    def set_pose(self, position, rotation):
        self._position = position
        self._rotation = rotation
        self.poseChanged.emit()

    mesh = Property(int, lambda self: self._mesh, constant=True)
    color = Property(QColor, lambda self: self._color, constant=True)
    scale = Property(QVector3D, lambda self: self._scale, constant=True)
    position = Property(QVector3D, lambda self: self._position, notify=poseChanged)
    rotation = Property(QQuaternion, lambda self: self._rotation, notify=poseChanged)


class CellScene(QObject):
    """The scene's node tree and meshes. set_joints() moves the parts."""

    def __init__(self, path, parent=None):
        super().__init__(parent)
        gltf, accessor = _read_glb(path)
        nodes = gltf["nodes"]
        self._parent = [-1] * len(nodes)
        for i, node in enumerate(nodes):
            for c in node.get("children", []):
                self._parent[c] = i
        # Parents before children
        self._order = []
        stack = list(reversed(gltf["scenes"][gltf.get("scene", 0)]["nodes"]))
        while stack:
            i = stack.pop()
            self._order.append(i)
            stack.extend(reversed(nodes[i].get("children", [])))

        self._local = []
        self._joints = {}    # joint name -> (node, axis, type)
        self._links = {}     # link name -> node
        for i, node in enumerate(nodes):
            T = np.eye(4)
            if "rotation" in node:
                T[:3, :3] = _quat_xyzw_to_R(node["rotation"])
            if "translation" in node:
                T[:3, 3] = node["translation"]
            self._local.append(T)
            extras = node.get("extras", {})
            j = extras.get("tesseract_joint")
            if j and j.get("type") in (1, 2, 3):
                self._joints[j["name"]] = (i, np.array(j["axis"], dtype=np.float64), j["type"])
            link = extras.get("tesseract_link")
            if link:
                self._links[link["name"]] = i

        mesh_ids = {}
        self._parts = []   # (node, CellPart)
        for i, node in enumerate(nodes):
            if "mesh" not in node:
                continue
            for k, prim in enumerate(gltf["meshes"][node["mesh"]]["primitives"]):
                key = (node["mesh"], k)
                if key not in mesh_ids:
                    positions = np.asarray(accessor(prim["attributes"]["POSITION"]), dtype=np.float32)
                    indices = np.asarray(accessor(prim["indices"]), dtype=np.uint32)
                    normals = _vertex_normals(positions, indices.reshape(-1, 3)).astype(np.float32)
                    vertices = np.ascontiguousarray(np.hstack([positions, normals]), dtype=np.float32)
                    mesh_ids[key] = len(_meshes)
                    _meshes.append((vertices, indices, positions.min(axis=0), positions.max(axis=0)))
                material = gltf["materials"][prim["material"]] if "material" in prim else {}
                color = _srgb(material.get("pbrMetallicRoughness", {}).get("baseColorFactor", [0.7, 0.7, 0.7, 1]))
                scale = QVector3D(*[float(v) for v in node.get("scale", [1, 1, 1])])
                self._parts.append((i, CellPart(mesh_ids[key], color, scale, self)))
        self.set_joints({})

    @Property("QVariantList", constant=True)
    def parts(self):
        return [p for _, p in self._parts]

    def link_pose(self, name, q=None):
        """The pose (4x4) of a link in the world"""
        return self._world(q or {})[self._links[name]]

    def _world(self, q):
        world = [None] * len(self._local)
        for i in self._order:
            T = self._local[i]
            for name, (node, axis, jtype) in self._joints.items():
                if node == i and name in q:
                    T = T.copy()
                    if jtype == 3:
                        T[:3, 3] += axis * q[name]
                    else:
                        T[:3, :3] = T[:3, :3] @ rox.rot(axis, q[name])
            p = self._parent[i]
            world[i] = T if p < 0 else world[p] @ T
        return world

    def set_joints(self, q):
        """Move the parts to joint positions q (dict joint name -> position)"""
        world = self._world(q)
        for node, part in self._parts:
            part.set_pose(*_qt_pose(world[node]))


@QmlElement
class CellGeometry(QQuick3DGeometry):
    """The geometry of one scene mesh, by mesh number (CellPart.mesh)"""
    meshChanged = Signal()

    def __init__(self, parent=None):
        super().__init__(parent)
        self._mesh = -1

    def _get_mesh(self):
        return self._mesh

    def _set_mesh(self, mesh):
        if mesh == self._mesh:
            return
        self._mesh = mesh
        vertices, indices, lo, hi = _meshes[mesh]
        self.clear()
        self.setStride(24)
        self.setPrimitiveType(QQuick3DGeometry.PrimitiveType.Triangles)
        self.addAttribute(QQuick3DGeometry.Attribute.Semantic.PositionSemantic, 0,
                          QQuick3DGeometry.Attribute.ComponentType.F32Type)
        self.addAttribute(QQuick3DGeometry.Attribute.Semantic.NormalSemantic, 12,
                          QQuick3DGeometry.Attribute.ComponentType.F32Type)
        self.addAttribute(QQuick3DGeometry.Attribute.Semantic.IndexSemantic, 0,
                          QQuick3DGeometry.Attribute.ComponentType.U32Type)
        self.setVertexData(QByteArray(vertices.tobytes()))
        self.setIndexData(QByteArray(indices.tobytes()))
        self.setBounds(QVector3D(*[float(v) for v in lo]), QVector3D(*[float(v) for v in hi]))
        self.update()
        self.meshChanged.emit()

    mesh = Property(int, _get_mesh, _set_mesh, notify=meshChanged)
