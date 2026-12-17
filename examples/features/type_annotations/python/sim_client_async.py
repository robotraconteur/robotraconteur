# cSpell: ignore rrtypes, rrrobot
"""asyncio client for robotraconteur-mini-training-sim.

Every Robot Raconteur async function takes a handler, or None to return an asyncio future. The future has the type
of the handler's first parameter, or None when the function returns nothing. The stubs give each future its type,
so the awaited values below are typed without annotations.
"""

from __future__ import annotations

import asyncio
import typing

import numpy as np
from RobotRaconteur.Client import RRN

if typing.TYPE_CHECKING:
    from rrtypes.com.robotraconteur.imaging import Camera
    from rrtypes.com.robotraconteur.robotics import robot as rrrobot
    from rrtypes.com.robotraconteur.robotics.tool import Tool


async def main() -> None:
    # AsyncConnectService(url, username, credentials, listener, handler) -> Future[Any]
    robot: rrrobot.Robot = await RRN.AsyncConnectService("rr+tcp://localhost:52511?service=robot", None, None, None,
                                                         None)
    gripper: Tool = await RRN.AsyncConnectService("rr+tcp://localhost:52521?service=gripper", None, None, None, None)
    camera: Camera = await RRN.AsyncConnectService("rr+tcp://localhost:59823?service=camera", None, None, None, None)

    # Wire.AsyncPeekInValue -> Future[tuple[RobotState | None, TimeSpec]]
    state, _ = await robot.robot_state.AsyncPeekInValue(None)
    assert state is not None
    q0 = state.joint_position.copy()

    consts = typing.cast("rrrobot.Constants", RRN.GetConstants("com.robotraconteur.robotics.robot", robot))
    await robot.async_set_command_mode(consts["RobotCommandMode"]["halt"], None)
    await robot.async_set_command_mode(consts["RobotCommandMode"]["jog"], None)
    mode = await robot.async_get_command_mode(None)  # Future[int]
    print("command mode", mode)

    # Jog the robot while capturing a frame and closing the gripper
    target = q0 + np.deg2rad([0, -10.0, 0, 0, 0, 0])
    jog = robot.async_jog_freespace(target, np.ones(6), True, None)  # Future[None]
    frame_future = camera.async_capture_frame(None)  # Future[Image | None]
    await gripper.async_close(None)
    img = await frame_future
    await jog
    if img is not None and img.image_info is not None:
        print("frame", img.image_info.width, "x", img.image_info.height, "while jogging")
    state, _ = await robot.robot_state.AsyncPeekInValue(None)
    if state is not None:
        # kin_chain_tcp is a Pose namedarray: orientation (w, x, y, z), then position (x, y, z)
        print("tcp position", np.round(RRN.NamedArrayToArray(state.kin_chain_tcp)[0, 4:], 3))

    await robot.async_jog_freespace(q0, np.ones(6), True, None)
    await gripper.async_open(None)

    # The callback form: handler types are checked as well
    done: asyncio.Future[None] = asyncio.get_running_loop().create_future()

    loop = asyncio.get_running_loop()

    def on_mode(value: rrrobot.RobotCommandMode | None, err: Exception | None) -> None:
        # Called from a Robot Raconteur thread
        print("command mode via callback", value, err)
        loop.call_soon_threadsafe(done.set_result, None)

    robot.async_get_command_mode(on_mode)
    await done

    await RRN.AsyncDisconnectService(robot, None)
    await RRN.AsyncDisconnectService(gripper, None)
    await RRN.AsyncDisconnectService(camera, None)


if __name__ == "__main__":
    asyncio.run(main())
