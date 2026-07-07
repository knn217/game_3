module;
// Shaders
#include <shared.hlsl>

// C++ standard
#include <array>

module camera;

std::array<float, 3> Camera::_forward() const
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
    auto f = this->_forward();
    float fx = f[0];
    float fy = f[1];
    float fz = f[2];
    // world up
    float ux = 0.0f;
    float uy = 1.0f;
    float uz = 0.0f;
    // right = up × forward
    float rx = uy * fz - uz * fy;
    float ry = uz * fx - ux * fz;
    float rz = ux * fy - uy * fx;
    float rl = std::sqrt(rx*rx + ry*ry + rz*rz);
    rx /= rl; ry /= rl; rz /= rl;
    // recompute up = forward × right
    ux = fy * rz - fz * ry;
    uy = fz * rx - fx * rz;
    uz = fx * ry - fy * rx;
    return hlslpp::float4x4(
         rx,  ry,  rz, -(rx*this->_px + ry*this->_py + rz*this->_pz),
         ux,  uy,  uz, -(ux*this->_px + uy*this->_py + uz*this->_pz),
         fx,  fy,  fz, -(fx*this->_px + fy*this->_py + fz*this->_pz),
         0,   0,   0,  1
    );
}

hlslpp::float4x4 Camera::_view_projection() const
{
    return mul(this->_projection(), this->_view());
}