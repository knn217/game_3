// BindFrag.slang
// module BindFrag;
#pragma once

// In Slang, structs auto-align to std140/std430 scalar rules.
// You can keep explicit fields or omit pads if you prefer Slang's struct layout engine.
export __extern_cpp public struct FragUniforms
{
    public float2 resolution;
    // public float2 _pad0;

    public float3 cameraPos;
    // public float  _pad1;

    public float3 cameraDir;
    // public float  _pad2;

    public float3 cameraRight;
    // public float  _pad3;

    public float3 cameraUp;
    // public float  _pad4;
};

// Bind constant buffer using Slang layout attributes.
// space3, register(b0) translates directly to vk::binding(0, 3) for Vulkan / SDL3 GPU
[vk::binding(0, 3)]
public ConstantBuffer<FragUniforms> fragUniforms;