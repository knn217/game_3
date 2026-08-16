// BindVert.slang
// module BindVert;
#pragma once

public struct VertUniforms
{
    public float4x4 viewProjection;
};

// Constant buffer bound to space1, register(b0)
[vk::binding(0, 1)]
public ConstantBuffer<VertUniforms> vertUniforms;

// Vertex input structure
public struct Vertex
{
    public float3 pos : POSITION0;
    // public uint colorId : TEXCOORD0;
};

// Shader output / material data structure
public struct ColorData
{
    public float4 colorRgba;
};