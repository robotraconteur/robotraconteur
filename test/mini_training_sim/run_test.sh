#!/bin/sh
# Test examples/mini_training_sim in podman: start the simulator under Xvfb, drive it with smoke_client.py, run the
# examples/standard_devices Python robot and camera clients against it, then stop it with SIGINT.
#
#   test/mini_training_sim/run_test.sh [wheel dir]
#
# The simulator is installed from its pyproject.toml. Its dependencies come from PyPI, or first from [wheel dir] if
# given, for example robotraconteur_live_demo/build/assets_wheel/dist to test an unpublished assets wheel.
# Logs and the camera images the clients received are written to $OUT_DIR (default: a new temporary directory).
# Not run by CI: it needs podman and takes a few minutes.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
WHEELS=
if [ -n "$1" ]; then
    WHEELS=$(cd "$1" && pwd)
fi
OUT=${OUT_DIR:-$(mktemp -d -t mini_training_sim_test.XXXXXX)}
mkdir -p "$OUT"

podman build -q -t localhost/mini-training-sim-test "$HERE" >/dev/null
rc=0
podman run --rm --shm-size=1g -v "$ROOT/examples":/examples:ro -v "$HERE":/tests:ro -v "$OUT":/out:Z \
    ${WHEELS:+-v "$WHEELS":/wheels:ro} -e FIND_LINKS="${WHEELS:+--find-links /wheels}" \
    localhost/mini-training-sim-test sh -c '
    set -e
    cp -r /examples/mini_training_sim /tmp/sim
    pip install -q --root-user-action=ignore $FIND_LINKS /tmp/sim
    pip install -q --root-user-action=ignore opencv-python-headless
    export QTWEBENGINE_DISABLE_SANDBOX=1
    cd /tmp
    Xvfb :99 -screen 0 1280x800x24 >/dev/null 2>&1 &
    export DISPLAY=:99
    robotraconteur-mini-training-sim > /out/sim.log 2>&1 &
    SIM=$!
    rc=0
    echo "--- smoke_client.py"
    python /tests/smoke_client.py /out/camera.jpg || rc=$?
    # The jog and position command clients loop forever: a timeout (exit 124) after 15 s is a pass
    for c in "robot_client_jog_freespace.py" "robot_client_position_command.py" "robot_client_trajectory.py ur"; do
        echo "--- standard_devices $c"
        r=0; (cd /examples/standard_devices/robot/python && timeout 15 python -u $c > /out/client.log 2>&1) || r=$?
        head -3 /out/client.log; echo "..."; tail -2 /out/client.log
        [ $r -eq 0 ] || [ $r -eq 124 ] || { echo "FAILED ($r): $c"; rc=1; }
    done
    for c in camera_client_capture_frame camera_client_capture_frame_compressed camera_client_image \
            camera_client_image_preview; do
        echo "--- standard_devices $c.py"
        (cd /examples/standard_devices/camera/python && timeout 60 python -u /tests/cv2_capture_shim.py /out/$c.png $c.py) \
            || { echo "FAILED: $c"; rc=1; }
    done
    kill -INT $SIM || true
    for i in 1 2 3 4 5 6 7 8 9 10; do kill -0 $SIM 2>/dev/null || break; sleep 0.5; done
    if kill -0 $SIM 2>/dev/null; then echo "FAILED: the simulator did not exit on SIGINT"; rc=1; fi
    exit $rc' || rc=$?
echo "Output in $OUT"
if [ $rc -eq 0 ]; then echo "PASS"; else echo "FAIL (see $OUT/sim.log)"; fi
exit $rc
