module;
// Shaders
#include <shared.hlsl>

// C++ standard
#include <array>

module camera;

hlslpp::float3 Camera::_dir() const
{
    float cy = std::cos(this->_yaw);
    float sy = std::sin(this->_yaw);
    float cp = std::cos(this->_pitch);
    float sp = std::sin(this->_pitch);
    return {
        cy * cp,
        sp,
        sy * cp
    };
}

hlslpp::float3 Camera::_right() const
{
    hlslpp::float3 world_up(0.0f, 1.0f, 0.0f);
    return hlslpp::normalize(hlslpp::cross(world_up, this->_dir()));
}

hlslpp::float3 Camera::_up() const
{
    return hlslpp::cross(this->_dir(), this->_right());
}

hlslpp::float4x4 Camera::_projection() const
{
    float f = 1.0f / std::tan(this->_fov * 0.5f * (3.1415926535f / 180.0f));
    return hlslpp::float4x4(
        f / this->_aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, this->_far_plane / (this->_far_plane - this->_near_plane),
        - this->_near_plane * this->_far_plane / (this->_far_plane - this->_near_plane),
        0, 0, 1, 0
    );
}

hlslpp::float4x4 Camera::_view() const
{
    hlslpp::float3 forward = _dir();
    hlslpp::float3 world_up(0.0f, 1.0f, 0.0f);
    hlslpp::float3 right = hlslpp::normalize(hlslpp::cross(world_up, forward));
    hlslpp::float3 up    = hlslpp::cross(forward, right);
    return hlslpp::float4x4(
        right.x,   right.y,   right.z,   -dot(right,    this->_pos),
        up.x,      up.y,      up.z,      -dot(up,       this->_pos),
        forward.x, forward.y, forward.z, -dot(forward,  this->_pos),
        0.0f,      0.0f,      0.0f,       1.0f
    );
}

hlslpp::float4x4 Camera::_view_projection() const
{
    return mul(this->_projection(), this->_view());
}