# cSpell: ignore rrtypes
"""Fixed size arrays with jaxtyping, using the camera of robotraconteur-mini-training-sim.

With ``robotraconteur-typegen --jaxtyping``, fixed size arrays in service definitions (``double[3,3] K`` in
``com.robotraconteur.imaging.camerainfo.CameraCalibration``) are typed with their shape, for example
``Float64[NDArray[float64], '3 3']``. Static type checkers see ``Annotated[NDArray[float64], '3 3']``: the dtype is
checked and the shape shows on hover. The shape is checked at runtime in your own functions decorated with
``@jaxtyped``, as ``project`` below.
"""

from __future__ import annotations

import typing

import numpy as np
from beartype import beartype
# jaxtyping does not annotate the typechecker parameter of jaxtyped
from jaxtyping import Float64, jaxtyped  # pyright: ignore[reportUnknownVariableType]
from numpy.typing import NDArray
from RobotRaconteur.Client import RRN

if typing.TYPE_CHECKING:
    from rrtypes.com.robotraconteur.geometry import Pose, Vector3
    from rrtypes.com.robotraconteur.imaging import Camera
    from rrtypes.com.robotraconteur.robotics.robot import Robot

Mat3 = Float64[NDArray[np.float64], "3 3"]


@jaxtyped(typechecker=beartype)
def project(K: Mat3, points: Float64[NDArray[np.float64], "n 3"]) -> Float64[NDArray[np.float64], "n 2"]:
    """Project camera frame points (z forward) to pixels. "n" must be the same for the input and the result"""
    uvw = points @ K.T
    return uvw[:, :2] / uvw[:, 2:]


def main() -> None:
    camera: Camera = RRN.ConnectService("rr+tcp://localhost:59823?service=camera")
    info = camera.camera_info
    assert info is not None and info.calibration is not None
    K = info.calibration.K  # hover: Float64[NDArray[float64], '3 3']
    print("K\n", np.round(K, 2))

    points = np.array([[0.0, 0.0, 1.0], [0.1, -0.05, 1.0], [-0.2, 0.1, 2.0]])
    print("pixels\n", np.round(project(K, points), 1))

    # Namedarrays: each has its own element type, and a single value is a one element array (shape '1')
    robot: Robot = RRN.ConnectService("rr+tcp://localhost:52511?service=robot")
    robot_info = robot.robot_info
    assert robot_info is not None and robot_info.chains
    chain = robot_info.chains[0]
    assert chain is not None
    axes: Vector3 = chain.H  # hover: Shaped[Vector3, '_']
    flange: Pose = chain.flange_pose  # hover: Shaped[Pose, '1']
    print("joint axes", axes.shape, "flange", flange.shape, RRN.NamedArrayToArray(flange).round(3))

    # Runtime shape check: a 3x4 matrix is not "3 3"
    try:
        project(np.hstack([K, np.zeros((3, 1))]), points)
    except Exception as e:
        print("rejected:", type(e).__name__, str(e).splitlines()[0])


if __name__ == "__main__":
    main()
