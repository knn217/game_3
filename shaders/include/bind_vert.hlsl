#ifndef BIND_VERT_HLSL
#define BIND_VERT_HLSL

#include "shared.hlsl"

// Vert shader use space 0,1
// Refer to SDL doc for info about bindings: https://wiki.libsdl.org/SDL3/SDL_CreateGPUShader#remarks
cbuffer HLSLPP_UniformBuffer_b0_vert SHADER_SYNTAX(: register(b0, space1))
{
    float3 _view_offset;
    float  _pad5;

    float4x4 _view_projection;
};

struct HLSLPP_Vertex
{
    float3 _pos SHADER_SYNTAX(: POSITION0);
    // uint   _color_id SHADER_SYNTAX(: TEXCOORD0);
};

struct HLSLPP_Color {
    float4 _color_rgba;
};

#endif