"""Smoke test client for the mini training simulator (run by run_test.sh with the simulator running).

    python smoke_client.py <camera image out.jpg>

Connects to the robot, gripper and camera; jogs the base joint 20 degrees, turns the gripper on and off, captures
raw and compressed frames, measures the camera streaming rate, and reads isoch_info from the camera and gripper."""
import sys
import time
import numpy as np
from RobotRaconteur.Client import *


def connect(url, tries=60):
    for i in range(tries):
        try:
            return RRN.ConnectService(url)
        except Exception as e:
            last = e
            time.sleep(0.5)
    raise last


robot = connect('rr+tcp://localhost:52511?service=robot')
gripper = connect('rr+tcp://localhost:52521?service=gripper')
camera = connect('rr+tcp://localhost:59823?service=camera')
print("robot", robot.robot_info.device_info.device.name)
rs = robot.robot_state.PeekInValue()[0]
print("q", np.round(rs.joint_position, 3), "mode", rs.command_mode)

consts = RRN.GetConstants("com.robotraconteur.robotics.robot", robot)
halt, jog = consts["RobotCommandMode"]["halt"], consts["RobotCommandMode"]["jog"]
robot.command_mode = halt
time.sleep(0.1)
robot.command_mode = jog
q0 = rs.joint_position.copy()
target = q0 + np.deg2rad([20, 0, 0, 0, 0, 0])
robot.jog_freespace(target, np.ones(6), True)
rs = robot.robot_state.PeekInValue()[0]
print("after jog", np.round(np.rad2deg(rs.joint_position - q0), 2))

gripper.close()
time.sleep(0.3)
print("tool flags", gripper.tool_state.PeekInValue()[0].tool_state_flags)
gripper.open()

t0 = time.time()
img = camera.capture_frame()
print("capture", img.image_info.width, img.image_info.height, img.data.shape, "mean", float(img.data.mean()),
      f"{time.time() - t0:.2f}s")
compressed = camera.capture_frame_compressed()
open(sys.argv[1], "wb").write(compressed.data.tobytes())
print("compressed bytes", len(compressed.data))

# Streaming rate: count preview_stream packets for 5 s
count = [0]


def on_packet(ep):
    while ep.Available > 0:
        ep.ReceivePacket()
        count[0] += 1


p = camera.preview_stream.Connect(-1)
p.PacketReceivedEvent += on_packet
camera.start_streaming()
time.sleep(1.0)
count[0] = 0
time.sleep(5.0)
camera.stop_streaming()
p.Close()
print(f"preview stream {count[0] / 5.0:.1f} fps (camera isoch_info.update_rate {camera.isoch_info.update_rate}, "
      f"gripper isoch_info.update_rate {gripper.isoch_info.update_rate})")
