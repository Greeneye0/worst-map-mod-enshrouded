// The camera's direction on the map (src/camera_heading.h) against the game's compass, on readings taken in the game
// 2027-01-01 (view matrix, and the compass's own angle at client + 0x1da0).
#include "../src/camera_heading.h"
#include <cstdio>
#include <limits>

static int fails = 0;
static void Check(bool ok, const char* what)
{
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    fails += !ok;
}

static float OffCompass(const float* view, float yaw)
{
    float x = 0.0f, z = 0.0f;
    if (!camera_heading::Of(view, x, z)) return 999.0f;
    return std::fabs(std::remainder(std::atan2(x, z) + yaw, 6.2831853f)) * 57.29578f;
}

int main()
{
    const float west[16] = {-1.26717453e-07f, -0.258819014f, -0.965925932f, 0, 1.23266251e-08f, 0.965925932f, -0.258819014f, 0,
                            1, -3.08536308e-08f, -1.15147344e-07f, 0, -1170.99963f, 82.8640823f, 3815.41089f, 0};
    const float turning[16] = {-0.402896732f, -0.236882865f, -0.884059429f, 0, 8.19564079e-08f, 0.965925872f, -0.258818984f, 0,
                               0.915245593f, -0.104277328f, -0.389168382f, 0, 420.657562f, 123.716888f, 3967.57471f, 0};
    const float strafing[16] = {-0.932036519f, -0.0937866494f, -0.350016654f, 0, 0, 0.965925694f, -0.258818924f, 0,
                                0.362363935f, -0.241228744f, -0.900278151f, 0, 3026.91528f, -245.912003f, 2588.75659f, 0};
    Check(OffCompass(west, 1.570796f) < 0.01f, "facing west, as the compass");
    Check(OffCompass(turning, 1.985476f) < 0.01f, "while the camera turns, as the compass");
    Check(OffCompass(strafing, 2.770790f) < 0.01f, "walking sideways, as the compass (the minimap was 8.9 degrees off)");

    float down[16]{}, x = 0.6f, z = 0.8f;
    down[6] = -1.0f;
    Check(!camera_heading::Of(down, x, z) && x == 0.6f && z == 0.8f, "straight down: the last direction is kept");
    down[2] = std::numeric_limits<float>::quiet_NaN();
    Check(!camera_heading::Of(down, x, z) && x == 0.6f && z == 0.8f, "no numbers: the last direction is kept");
    printf("%d failed\n", fails);
    return fails ? 1 : 0;
}
