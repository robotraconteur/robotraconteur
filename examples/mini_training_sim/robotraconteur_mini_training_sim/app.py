"""Mini training simulator: a simulated UR5e robot, vacuum gripper and overhead camera in one desktop window.

The services use the Robot Raconteur standard types and the same URLs as robotraconteur_training_sim, so the
examples in examples/standard_devices work with it:

  rr+tcp://localhost:52511?service=robot    com.robotraconteur.robotics.robot.Robot
  rr+tcp://localhost:52521?service=gripper  com.robotraconteur.robotics.tool.Tool
  rr+tcp://localhost:59823?service=camera   com.robotraconteur.imaging.Camera

The window (main.qml) draws the work cell with Qt Quick 3D, using the scene model and layout from the
robotraconteur-mini-training-sim-assets package (scene.py loads it). It shows the overhead camera's view, which also
renders the images the camera service sends, and has jog and gripper buttons. The simulation (ur5e_sim.py) runs in
the same process; Panel carries the messages between them. Close the window or press Ctrl+C to stop.

Run with the robotraconteur-mini-training-sim command or python -m robotraconteur_mini_training_sim.
"""

import os
import signal
import sys
import time

import numpy as np
import general_robotics_toolbox as rox
from PySide6.QtCore import (QBuffer, QByteArray, QIODevice, QObject, QSize, Qt, QTimer, QUrl, Property, Signal,
                            Slot)
from PySide6.QtGui import QColor, QGuiApplication, QQuaternion, QVector3D
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickItem

import robotraconteur_mini_training_sim_assets as assets

from . import scene as cell_scene
from . import ur5e_sim

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG_DIR = os.path.join(HERE, "config")

JOINTS = ["shoulder_pan_joint", "shoulder_lift_joint", "elbow_joint", "wrist_1_joint", "wrist_2_joint",
          "wrist_3_joint"]
LIMITS_DEG = [360, 360, 180, 360, 360, 360]
NOTICE_TIME_MS = 5000

DEBUG = False


def debug(msg):
    if DEBUG:
        print(f"[mini_training_sim debug {time.monotonic():.3f}] {msg}", flush=True)


def _qt_pose(position, quaternion_wxyz):
    return QVector3D(*[float(v) for v in position]), QQuaternion(*[float(v) for v in quaternion_wxyz])


class Block(QObject):
    poseChanged = Signal()

    def __init__(self, name, color, size, parent=None):
        super().__init__(parent)
        self.name = name
        self._color = cell_scene._srgb(color)
        self._size = float(size)
        self._position = QVector3D()
        self._rotation = QQuaternion()

    def set_pose(self, position, quaternion_wxyz):
        self._position, self._rotation = _qt_pose(position, quaternion_wxyz)
        self.poseChanged.emit()

    color = Property(QColor, lambda self: self._color, constant=True)
    size = Property(float, lambda self: self._size, constant=True)
    position = Property(QVector3D, lambda self: self._position, notify=poseChanged)
    rotation = Property(QQuaternion, lambda self: self._rotation, notify=poseChanged)


class Panel(QObject):
    """The window's side of the simulation.

    Acts as the ur5e_sim.Ur5eCell relay: messages from the simulation (any thread) are queued to the GUI thread,
    where they move the robot and the blocks and render camera images. The window's buttons call its slots, which
    send messages to the simulation."""

    _message = Signal(object)
    stateChanged = Signal()
    noticeChanged = Signal()

    def __init__(self, cell, scene, parent=None):
        super().__init__(parent)
        self.cell = None   # the Ur5eCell, set before start
        self._cell_info = cell
        self._scene = scene
        self._ready = False
        self._capture_view = None
        self._grabs = {}
        self._notice = ""
        self._notice_timer = QTimer(self)
        self._notice_timer.setSingleShot(True)
        self._notice_timer.timeout.connect(lambda: self._set_notice(""))
        self._state = self._display_state(None)
        self._last_state = None
        self._blocks = {b["name"]: Block(b["name"], b["color"], b["size"], self) for b in cell["blocks"]}
        for b in cell["blocks"]:
            yaw = b.get("yaw", 0.0)
            self._blocks[b["name"]].set_pose(b["position"], [np.cos(yaw / 2), 0, 0, np.sin(yaw / 2)])

        cam = cell["camera"]
        self._camera_size = (int(cam["width"]), int(cam["height"]))
        self._camera_fov = float(cam["vertical_fov_deg"])
        try:
            T = scene.link_pose("camera_optical")
            R, p = T[:3, :3], T[:3, 3]
        except KeyError:
            r, pi, y = cam["rpy"]
            R = rox.rot([0, 0, 1], y) @ rox.rot([0, 1, 0], pi) @ rox.rot([1, 0, 0], r)
            p = cam["position"]
        # Qt cameras look along -z with y up; the optical frame looks along +z with y down
        R = R @ rox.rot([1, 0, 0], np.pi)
        self._camera_position, self._camera_rotation = _qt_pose(p, rox.R2q(R))

        t = cell.get("place_target")
        self._place_bars = []
        if t:
            (x, y), s, w = t["position"], t["size"], 0.004
            self._place_bars = [[x, y - s / 2, s + w, w], [x, y + s / 2, s + w, w],
                                [x - s / 2, y, w, s + w], [x + s / 2, y, w, s + w]]

        self._message.connect(self._on_message, Qt.ConnectionType.QueuedConnection)

    def attach(self, capture_view):
        """The window is up: start rendering camera images and get the scene state"""
        self._capture_view = capture_view
        self._ready = True
        self._send({"event": "hello"})

    # The Ur5eCell relay

    @property
    def connected(self):
        return self._ready

    def broadcast(self, msg):
        self._message.emit(msg)

    def send_to_renderer(self, msg):
        if not self._ready:
            return False
        self._message.emit(msg)
        return True

    # Messages from the simulation (GUI thread)

    def _on_message(self, msg):
        event, data = msg.get("event"), msg.get("data")
        if DEBUG and event not in ("state", "capture"):
            debug(f"sim -> panel: {event}")
        if event == "state":
            self._on_state(data)
        elif event == "blocks":
            self._set_blocks(data)
        elif event == "capture":
            self._capture(data)
        elif event == "notice":
            self._set_notice(str(data))

    def _on_state(self, s):
        self._last_state = s
        self._scene.set_joints(dict(zip(JOINTS, s["q"])))
        if s.get("blocks"):
            self._set_blocks(s["blocks"])
        self._state = self._display_state(s)
        self.stateChanged.emit()

    def _set_blocks(self, blocks):
        for b in blocks:
            block = self._blocks.get(b["name"])
            if block is not None:
                block.set_pose(b["position"], b["quaternion"])

    @staticmethod
    def _display_state(s):
        if s is None:
            return {"status": "Starting the simulation...", "mode": "-", "enabled": True, "tcp": "-",
                    "gripper": "-", "gripperClosed": False, "degrees": ["-"] * 6, "fractions": [0.5] * 6}
        g = s["gripper"]
        deg = [float(np.rad2deg(v)) for v in s["q"]]
        return {
            "status": "Simulation running",
            "mode": s["mode"],
            "enabled": bool(s["enabled"]),
            "tcp": ", ".join(f"{v:.3f}" for v in s["tcp"]),
            "gripper": (f"on, holding {g['attached']}" if g["attached"] else "on (nothing held)")
            if g["closed"] else "off",
            "gripperClosed": bool(g["closed"]),
            "degrees": [f"{d:.1f}°" for d in deg],
            "fractions": [(d + lim) / (2 * lim) for d, lim in zip(deg, LIMITS_DEG)],
        }

    def _set_notice(self, text):
        self._notice = text
        if text:
            self._notice_timer.start(NOTICE_TIME_MS)
        self.noticeChanged.emit()

    # Camera images

    def _capture(self, d):
        fid = int(d["id"])
        # Qt only renders a window that is shown on the screen
        window = self._capture_view.window()
        result = None
        if window is not None and window.isExposed():
            result = self._capture_view.grabToImage(QSize(int(d["width"]), int(d["height"])))
        if result is None:
            self.cell.frames.on_frame(fid, error="the window is minimized or hidden: the camera images are rendered "
                                                 "by the window, so it must be shown on the screen")
            return
        self._grabs[fid] = result
        quality = int(round(float(d.get("quality", 0.9)) * 100))
        result.ready.connect(lambda: self._grabbed(fid, quality))
        QTimer.singleShot(int(ur5e_sim.CAPTURE_TIMEOUT * 1000), lambda: self._grab_timeout(fid))

    def _grab_timeout(self, fid):
        if self._grabs.pop(fid, None) is not None:
            self.cell.frames.on_frame(fid, error="the window did not render the camera image in time")

    def _grabbed(self, fid, quality):
        result = self._grabs.pop(fid, None)
        if result is None:
            return
        data = QByteArray()
        buf = QBuffer(data)
        buf.open(QIODevice.OpenModeFlag.WriteOnly)
        if not result.image().save(buf, "JPG", quality):
            self.cell.frames.on_frame(fid, error="JPEG encoding failed")
            return
        buf.close()
        self.cell.frames.on_frame(fid, jpeg=bytes(data))

    # Window controls

    def _send(self, msg):
        if DEBUG and msg.get("event") != "jog":
            debug(f"panel -> sim: {msg.get('event')}")
        reply = self.cell.handle_panel_message(msg)
        if reply is not None:
            self._on_message(reply)

    @Slot(int, int)
    def jog(self, joint, direction):
        self._send({"event": "jog", "data": {"joint": joint, "dir": direction}})

    @Slot()
    def jogStop(self):
        self._send({"event": "jog_stop"})

    @Slot()
    def toggleGripper(self):
        closed = bool(self._last_state and self._last_state["gripper"]["closed"])
        self._send({"event": "gripper", "data": {"close": not closed}})

    @Slot()
    def halt(self):
        self._send({"event": "halt"})

    @Slot()
    def toggleEnable(self):
        enabled = self._last_state is None or self._last_state["enabled"]
        self._send({"event": "disable" if enabled else "enable"})

    @Slot()
    def resetScene(self):
        self._send({"event": "reset_scene"})

    # Properties for main.qml

    state = Property("QVariantMap", lambda self: self._state, notify=stateChanged)
    notice = Property(str, lambda self: self._notice, notify=noticeChanged)
    blocks = Property("QVariantList", lambda self: list(self._blocks.values()), constant=True)
    placeTargetBars = Property("QVariantList", lambda self: self._place_bars, constant=True)
    cameraPosition = Property(QVector3D, lambda self: self._camera_position, constant=True)
    cameraRotation = Property(QQuaternion, lambda self: self._camera_rotation, constant=True)
    cameraFieldOfView = Property(float, lambda self: self._camera_fov, constant=True)
    cameraWidth = Property(int, lambda self: self._camera_size[0], constant=True)
    cameraHeight = Property(int, lambda self: self._camera_size[1], constant=True)


USAGE = """usage: robotraconteur-mini-training-sim [--debug]

  --debug  print the messages between the window and the simulation"""


def main():
    global DEBUG
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        print(USAGE)
        return
    DEBUG = "--debug" in args
    unknown = [a for a in args if a != "--debug"]
    if unknown:
        print(f"unknown option {unknown[0]}\n{USAGE}", file=sys.stderr)
        sys.exit(2)

    app = QGuiApplication(sys.argv[:1])
    app.setApplicationName("Robot Raconteur Mini Training Simulator")

    cell_info = assets.cell()
    scene = cell_scene.CellScene(str(assets.web_dir().joinpath("ur5e_scene.glb")))
    panel = Panel(cell_info, scene)
    cell = ur5e_sim.Ur5eCell(cell_info, CONFIG_DIR, panel)
    panel.cell = cell
    cell.start()

    engine = QQmlApplicationEngine()
    engine.rootContext().setContextProperty("cellScene", scene)
    engine.rootContext().setContextProperty("panel", panel)
    engine.load(QUrl.fromLocalFile(os.path.join(HERE, "main.qml")))
    if not engine.rootObjects():
        cell.close()
        sys.exit("The window could not be created (see the QML errors above)")
    window = engine.rootObjects()[0]
    panel.attach(window.findChild(QQuickItem, "captureView"))

    state_timer = QTimer()
    state_timer.timeout.connect(cell.publish_state)
    state_timer.start(int(ur5e_sim.STATE_PERIOD * 1000))

    # Ctrl+C in the terminal: Python only handles signals while it runs, so wake it up regularly
    signal.signal(signal.SIGINT, lambda *_: app.quit())
    wake_timer = QTimer()
    wake_timer.timeout.connect(lambda: None)
    wake_timer.start(200)

    try:
        ret = app.exec()
        debug(f"Qt event loop ended ({ret})")
    finally:
        state_timer.stop()
        cell.close()
    sys.exit(ret)
