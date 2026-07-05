#ifndef BIND_FRAG_HLSL
#define BIND_FRAG_HLSL

#include "shared.hlsl"

// Frag shader use space 2,3
// Refer to SDL doc for info about bindings: https://wiki.libsdl.org/SDL3/SDL_CreateGPUShader#remarks
cbuffer HLSLPP_UniformBuffer_b0_frag SHADER_SYNTAX(: register(b0, space3))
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
};


#endif