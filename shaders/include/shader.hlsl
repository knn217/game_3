#ifndef SHADER_HLSL
#define SHADER_HLSL

cbuffer Constants : register(b0, space3)
{
    float2 iResolution;
    float  iTime;
    float  _pad;
};

struct VSOutput {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

#endif