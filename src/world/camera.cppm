
module;

// Shaders
#include <shared.hlsl>

// C++ standard
#include <array>

export module camera;

export struct Camera
{
public:
    hlslpp::float3 _dir() const;
    hlslpp::float3 _up() const;
    hlslpp::float3 _right() const;
    hlslpp::float4x4 _projection() const;
    hlslpp::float4x4 _view() const;
    hlslpp::float4x4 _view_projection() const;
    // position
    hlslpp::float3 _pos{};
    // orientation (yaw/pitch is enough for now)
    float _yaw{};   // left/right
    float _pitch{}; // up/down
    // projection
    float _fov = 70.0f;
    float _aspect = 16.0f / 9.0f;
    float _near_plane = 0.1f;
    float _far_plane  = 1000.0f;
};