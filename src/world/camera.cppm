
module;

// Shaders
#include <shared.hlsl>

// C++ standard
#include <array>

export module camera;

export class Camera
{
public:
    std::array<float, 3> _forward() const;
    hlslpp::float4x4 _projection() const;
    hlslpp::float4x4 _view() const;
    hlslpp::float4x4 _view_projection() const;
private:
    // position
    float _px{}, _py{}, _pz{};

    // orientation (yaw/pitch is enough for now)
    float _yaw{};   // left/right
    float _pitch{}; // up/down

    // projection
    float _fov = 70.0f;
    float _aspect = 16.0f / 9.0f;
    float _near_plane = 0.1f;
    float _far_plane  = 1000.0f;
};