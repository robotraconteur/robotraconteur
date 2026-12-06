"""Mini training simulator: a simulated UR5e robot, vacuum gripper and overhead camera in one desktop window.

The services use the Robot Raconteur standard types and the same URLs as robotraconteur_training_sim, so the
examples in examples/standard_devices work with it:

  rr+tcp://localhost:52511?service=robot    com.robotraconteur.robotics.robot.Robot
  rr+tcp://localhost:52521?service=gripper  com.robotraconteur.robotics.tool.Tool
  rr+tcp://localhost:59823?service=camera   com.robotraconteur.imaging.Camera

The window is a Qt WebEngine view of the three.js work cell panel from the robotraconteur-mini-training-sim-assets
package. The panel draws the cell, renders the camera images and has jog and gripper buttons. It talks to the
simulation (ur5e_sim.py) through QWebChannel. Close the window or press Ctrl+C to stop.

Run with the robotraconteur-mini-training-sim command or python -m robotraconteur_mini_training_sim.
"""

import json
import os
import signal
import sys

from PySide6.QtCore import QBuffer, QByteArray, QFile, QIODevice, QObject, QTimer, QUrl, Signal, Slot
from PySide6.QtWebChannel import QWebChannel
from PySide6.QtWebEngineCore import QWebEngineProfile, QWebEngineUrlRequestJob, QWebEngineUrlScheme, \
    QWebEngineUrlSchemeHandler
from PySide6.QtWebEngineWidgets import QWebEngineView
from PySide6.QtWidgets import QApplication

import robotraconteur_mini_training_sim_assets as assets

from . import ur5e_sim

SCHEME = b"rrsim"
PANEL_URL = "rrsim://panel/index.html"
CONFIG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "config")

MIME_TYPES = {
    ".html": b"text/html", ".js": b"text/javascript", ".css": b"text/css", ".json": b"application/json",
    ".glb": b"model/gltf-binary", ".png": b"image/png",
}


class PanelSchemeHandler(QWebEngineUrlSchemeHandler):
    """Serves the panel files from the assets package at rrsim://panel/. The panel loads its scripts as ES modules,
    which Qt WebEngine does not allow from file:// URLs."""

    def __init__(self, web_dir, parent=None):
        super().__init__(parent)
        self._web_dir = web_dir

    def requestStarted(self, job):
        path = job.requestUrl().path().lstrip("/")
        if path == "qwebchannel.js":
            # The JavaScript side of QWebChannel, built into Qt
            f = QFile(":/qtwebchannel/qwebchannel.js")
            data = f.readAll().data() if f.open(QIODevice.ReadOnly) else None
        else:
            data = None
            target = self._web_dir.joinpath(*[p for p in path.split("/") if p not in ("", ".", "..")])
            if target.is_file():
                data = target.read_bytes()
        if data is None:
            job.fail(QWebEngineUrlRequestJob.Error.UrlNotFound)
            return
        buf = QBuffer(parent=job)
        buf.setData(QByteArray(data))
        buf.open(QIODevice.ReadOnly)
        job.reply(MIME_TYPES.get(os.path.splitext(path)[1], b"application/octet-stream"), buf)


class PanelRelay(QObject):
    """The relay between ur5e_sim.Ur5eCell and the panel, registered in the QWebChannel as "panel".

    The panel calls send() with a JSON message; messages to the panel go out on the message signal. Robot Raconteur
    threads may send messages (camera capture requests), so they are queued to the GUI thread first."""

    message = Signal(str)
    _post = Signal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.cell = None
        self.connected = False
        self._post.connect(self.message)   # queued when emitted from another thread

    def broadcast(self, msg):
        if self.connected:
            self._post.emit(json.dumps(msg))

    def send_to_renderer(self, msg):
        if not self.connected:
            return False
        self._post.emit(json.dumps(msg))
        return True

    @Slot(str)
    def send(self, text):
        msg = json.loads(text)
        if msg.get("event") == "hello":
            self.connected = True
            self.message.emit(json.dumps({"event": "sandbox_ready", "data": True}))
        reply = self.cell.handle_panel_message(msg)
        if reply is not None:
            self.message.emit(json.dumps(reply))


def main():
    # The 3D view needs WebGL. Chromium turns it off on some graphics drivers, including the software renderers
    # used in virtual machines; turn it back on.
    flags = os.environ.get("QTWEBENGINE_CHROMIUM_FLAGS", "")
    if "--ignore-gpu-blocklist" not in flags:
        os.environ["QTWEBENGINE_CHROMIUM_FLAGS"] = (flags + " --ignore-gpu-blocklist").strip()

    scheme = QWebEngineUrlScheme(SCHEME)
    scheme.setSyntax(QWebEngineUrlScheme.Syntax.Host)
    scheme.setFlags(QWebEngineUrlScheme.Flag.SecureScheme | QWebEngineUrlScheme.Flag.LocalScheme
                    | QWebEngineUrlScheme.Flag.LocalAccessAllowed | QWebEngineUrlScheme.Flag.CorsEnabled
                    | QWebEngineUrlScheme.Flag.FetchApiAllowed)
    QWebEngineUrlScheme.registerScheme(scheme)

    app = QApplication(sys.argv)
    app.setApplicationName("Robot Raconteur Mini Training Simulator")

    relay = PanelRelay()
    cell = ur5e_sim.Ur5eCell(assets.cell(), CONFIG_DIR, relay)
    relay.cell = cell
    cell.start()

    handler = PanelSchemeHandler(assets.web_dir())
    QWebEngineProfile.defaultProfile().installUrlSchemeHandler(SCHEME, handler)

    view = QWebEngineView()
    channel = QWebChannel(view.page())
    channel.registerObject("panel", relay)
    view.page().setWebChannel(channel)

    def on_load_started():
        relay.connected = False   # a reload: wait for the new page's hello
    view.loadStarted.connect(on_load_started)

    view.setWindowTitle("Robot Raconteur Mini Training Simulator (UR5e)")
    view.resize(1280, 800)
    view.load(QUrl(PANEL_URL))
    view.show()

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
    finally:
        state_timer.stop()
        cell.close()
    sys.exit(ret)
