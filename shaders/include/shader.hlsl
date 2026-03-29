#ifndef SHADER_HLSL
#define SHADER_HLSL

#include "shared.hlsl"

struct HLSLPP_Vertex
{
    float3 _pos SHADER_SYNTAX(: POSITION0);
    uint   _color_id SHADER_SYNTAX(: TEXCOORD0);
};

struct HLSLPP_Color {
    float4 _color_rgba;
};

cbuffer HLSLPP_UniformBuffer_b0 SHADER_SYNTAX(: register(b0, space3))
{
    float2 iResolution;
    float  iTime;
    float  _pad;
};


#endif