#ifndef SHADER_HLSL
#define SHADER_HLSL

#include "shared.hlsl"

struct HLSLPP_Vertex
{
    float3 _pos SHADER_SYNTAX(: POSITION0);
    // uint   _color_id SHADER_SYNTAX(: TEXCOORD0);
};

struct HLSLPP_Color {
    float4 _color_rgba;
};

cbuffer HLSLPP_UniformBuffer_b0 SHADER_SYNTAX(: register(b0, space3))
{
    float2 _resolution;
    float2 _pad0;

    float3 _camera_pos;
    float  _pad1;

    float3 _camera_dir;
    float  _pad2;

    float3 _camera_right;
    float  _pad3;

    float3 _camera_up;
    float  _pad4;

    float3 _view_offset;
    float  _pad5;

    float4x4 _view_projection;
};


#endif