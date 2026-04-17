
module;

// C++ standard
#include <array>
#include <cmath>

export module camera;

struct Camera
{
    // position
    float px{}, py{}, pz{};

    // orientation (yaw/pitch is enough for now)
    float yaw{};   // left/right
    float pitch{}; // up/down

    // projection
    float fov = 70.0f;
    float aspect = 16.0f / 9.0f;
    float near_plane = 0.1f;
    float far_plane  = 1000.0f;

    // ---- direction vector ----
    std::array<float, 3> forward() const
    {
        float cy = std::cos(yaw);
        float sy = std::sin(yaw);
        float cp = std::cos(pitch);
        float sp = std::sin(pitch);

        return {
            cy * cp,
            sp,
            sy * cp
        };
    }
};