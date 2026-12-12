# cSpell: ignore rrtypes
"""Mistakes the type checker catches. Every marked line is reported by Pylance, mypy and Pyright; this file is not
meant to run."""

from __future__ import annotations

import typing

import numpy as np
from RobotRaconteur.Client import RRN

if typing.TYPE_CHECKING:
    from rrtypes.com.robotraconteur.geometry import Vector3
    from rrtypes.com.robotraconteur.imaging import Camera
    from rrtypes.com.robotraconteur.robotics.robot import Robot
    from rrtypes.com.robotraconteur.robotics.tool import Tool


async def mistakes(robot: Robot, gripper: Tool, camera: Camera) -> None:
    robot.jog_freespace(np.zeros(6), np.ones(6))  # error: missing the wait argument
    robot.command_mode = "jog"  # error: enums are int
    gripper.grab()  # error: Tool has no member grab

    state, _ = robot.robot_state.PeekInValue()
    print(state.joint_position)  # error: state may be None

    img = await camera.async_capture_frame(None)
    print(img.image_info)  # error: the frame may be None

    def wrong_handler(img: object) -> None: ...

    camera.async_capture_frame(wrong_handler)  # error: the handler also receives the error

    mode: str = await robot.async_get_command_mode(None)  # error: the future value is int
    print(mode)

    RRN.ConnectService("rr+tcp://localhost:52511?service=robot", timeout=5)  # error: no timeout parameter

    info = robot.robot_info
    chain = info.chains[0] if info is not None and info.chains else None
    if chain is not None:
        axis: Vector3 = chain.flange_pose  # error: a Pose is not a Vector3
        print(axis)
