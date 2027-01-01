#pragma once
// Which way the camera looks on the map, out of the game's view matrix (client + 0x1d20, 16 floats). It is the direction
// the game's compass shows (its strip: the bearing -yaw, client + 0x1da0). No game code here (tests/test_camera_heading.cpp).
#include <cmath>

namespace camera_heading {

// x grows to the east, z to the north, length 1. False, and both left alone, when the camera looks straight down or up
// (within 3 degrees) or the matrix holds no numbers.
// Not the line from the camera to the character: walking sideways the camera trails to one side, and the minimap's N
// (Camera Up) then stood 6 to 9 degrees off the compass (AM1908, Nexus bug 1205204, 2026-12-30).
inline bool Of(const float* view, float& x, float& z)
{
    const float fx = view[2], fz = view[10], length = std::hypot(fx, fz);
    if (!std::isfinite(length) || length < 0.05f) return false;
    x = fx / length;
    z = fz / length;
    return true;
}

} // namespace camera_heading
