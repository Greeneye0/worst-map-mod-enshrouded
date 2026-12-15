"""Check a fixed-camera Conservatory recording for the blue dropout.

Use a full-window capture of section 1, floor 1, centred at X3210.3 Z7634.7,
yaw -7.7, tilt 51, distance 39.4. This colour test is specific to the atrium.
Run with Python and opencv-python. Exit 1 for dropouts, 2 for unreadable input.
"""
import argparse
import sys

import cv2


def check(path):
    capture = cv2.VideoCapture(path)
    fps = capture.get(cv2.CAP_PROP_FPS)
    count = blank = longest = run = 0
    first = None
    try:
        while True:
            ok, image = capture.read()
            if not ok:
                break
            h, w = image.shape[:2]
            # Exclude the controls, the blue sky around the walls and the legend.
            sample = image[h // 3:2 * h // 3:12, w // 4:3 * w // 4:12]
            blue = sample[:, :, 0].astype("int16") - sample[:, :, 2]
            if (blue > 15).mean() > 0.75:
                if first is None:
                    first = count
                run += 1
                longest = max(longest, run)
                blank += 1
            else:
                run = 0
            count += 1
    finally:
        capture.release()
    if not count:
        print(f"Cannot read {path}", file=sys.stderr)
        return 2
    print(f"{blank}/{count} blue frames, longest run {longest} frames")
    if first is not None and fps > 0:
        print(f"First dropout at {first / fps:.2f}s")
    return int(blank > 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("video")
    sys.exit(check(parser.parse_args().video))
