# Robot Raconteur Mini Training Simulator

A small desktop simulator with a Universal Robots UR5e robot, a vacuum gripper, three blocks on a table, and an
overhead camera. It is a lightweight stand-in for
[robotraconteur_training_sim](https://github.com/robotraconteur-contrib/robotraconteur_training_sim): it has no
physics engine and does not need Gazebo or ROS, but it uses the same Robot Raconteur standard types and the same
URLs, so the [standard devices examples](../standard_devices) work with it unchanged.

| Device | URL | Type |
|---|---|---|
| UR5e robot | `rr+tcp://localhost:52511?service=robot` | `com.robotraconteur.robotics.robot.Robot` |
| Vacuum gripper | `rr+tcp://localhost:52521?service=gripper` | `com.robotraconteur.robotics.tool.Tool` |
| Overhead camera | `rr+tcp://localhost:59823?service=camera` | `com.robotraconteur.imaging.Camera` |

The same work cell runs in the browser on the
[Robot Raconteur live demo](https://github.com/robotraconteur/robotraconteur_live_demo) UR5e page.

## Running

Python 3.9 or newer is required. The simulator is a Python package; install it in a virtual environment. From this
directory:

```sh
python -m venv venv
source venv/bin/activate          # Windows: venv\Scripts\activate
pip install .
robotraconteur-mini-training-sim
```

To use the simulator without cloning the Robot Raconteur repository, install it directly from GitHub:

```sh
pip install "robotraconteur-mini-training-sim @ git+https://github.com/robotraconteur/robotraconteur.git#subdirectory=examples/mini_training_sim"
```

`python -m robotraconteur_mini_training_sim` also starts the simulator. When changing the simulator, install it
with `pip install -e .` so the changes take effect without reinstalling.

A window shows the work cell. Drag to rotate the view, scroll to zoom. Hold the joint buttons to jog the robot,
and use the buttons below them to turn the gripper on and off, halt, enable, or reset the scene. Close the window or
press Ctrl+C in the terminal to stop the simulator.

Then run a client in another terminal, for example:

```sh
cd ../standard_devices/robot/python
python robot_client_trajectory.py ur
```

The vacuum gripper picks up a block when it is turned on (`close()`) with the suction cup touching the top of the
block, and drops it when it is turned off (`open()`). The camera images are rendered by the 3D view in the window,
so the camera only works while the window is open.

## Files

- [pyproject.toml](pyproject.toml) - The package definition and its dependencies
- [robotraconteur_mini_training_sim/app.py](robotraconteur_mini_training_sim/app.py) - The desktop application: runs
  the simulation and the window in the same process
- [robotraconteur_mini_training_sim/main.qml](robotraconteur_mini_training_sim/main.qml) - The window: the work cell in
  Qt Quick 3D, the camera view, and the jog and gripper controls
- [robotraconteur_mini_training_sim/scene.py](robotraconteur_mini_training_sim/scene.py) - Loads the work cell model
  and moves the robot links to the joint angles
- [robotraconteur_mini_training_sim/ur5e_sim.py](robotraconteur_mini_training_sim/ur5e_sim.py) - The simulated
  robot (using [robotraconteur_abstract_robot](https://github.com/robotraconteur/robotraconteur_abstract_robot_python)),
  vacuum gripper, and camera services
- [robotraconteur_mini_training_sim/config](robotraconteur_mini_training_sim/config) - The device info files for
  the robot, gripper, and camera

The UR5e work cell model (`ur5e_scene.glb`) and the work cell layout (`cell.json`) come from the
[robotraconteur-mini-training-sim-assets](https://pypi.org/project/robotraconteur-mini-training-sim-assets/)
package, which is installed as a dependency.

## Troubleshooting

- Run `robotraconteur-mini-training-sim --debug` to print the messages between the window and the simulation.
- The camera images are rendered by the camera view in the window, so the camera only works while the window is
  shown on the screen (not minimized).
- On Linux, when started from a terminal inside a Snap application such as the VS Code Snap, the window may crash
  with `GLib-GIO-ERROR ... does not contain a key named 'antialiasing'`. The Snap's environment variables point Qt to
  the wrong GNOME settings. Start the simulator from a regular terminal instead.
- If the 3D view stays empty or OpenGL errors are printed on Linux, for example in a virtual machine, try software
  rendering: `LIBGL_ALWAYS_SOFTWARE=1 robotraconteur-mini-training-sim`.
