"""Run an OpenCV example client unmodified, but save what it shows instead of opening a window.

    python cv2_capture_shim.py <out.png> <client.py> [args]

cv2.imshow writes the image to <out.png>; cv2.waitKey returns "no key" until a few frames were shown, then a key,
so the streaming clients leave their loops."""
import runpy
import sys
import time

import cv2

out = sys.argv[1]
shown = [0]
t0 = time.monotonic()


def imshow(name, img):
    shown[0] += 1
    cv2.imwrite(out, img)
    print(f"imshow #{shown[0]} {img.shape} {img.dtype} at {time.monotonic() - t0:.1f}s", flush=True)


def wait_key(delay=0):
    time.sleep(max(delay, 1) / 1000.0)
    if delay == 0 or shown[0] >= 5:
        return ord("q")
    if time.monotonic() - t0 > 30:
        raise RuntimeError("no frames shown within 30 s")
    return -1


cv2.imshow = imshow
cv2.waitKey = wait_key
cv2.namedWindow = lambda *a, **k: None
cv2.destroyAllWindows = lambda *a, **k: None
sys.argv = sys.argv[2:]
runpy.run_path(sys.argv[0], run_name="__main__")
