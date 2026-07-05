#include "bind_vert.hlsl"

StructuredBuffer<HLSLPP_Color> Colors : register(t0, space0);

struct VertOutput 
{
    // 1. POSITION (Mandatory)
    float4 _pos      : SV_Position;

    // 2. TEXTURE MAPPING
    // float2 _uv       : TEXCOORD0;
    
    // 3. LIGHTING DATA
    // float3 _normal   : NORMAL;      // The direction the surface faces
    // float3 _tangent  : TANGENT;     // Used for Normal Mapping (bumps/detail)
    
    // 4. COLOR & TINT
    float4 _color    : COLOR0;
    
    // 5. WORLD DATA (For advanced lighting)
    // float3 _world_pos : TEXCOORD1;   // Raw 3D position in the world
};

#define VertInput   HLSLPP_Vertex

// VertOutput main(VertInput input) {
//     VertOutput output;
//     output._pos = float4(input._pos, 1.0f);
//     // output._color = Colors[input._color_id]._color_rgba; // Query color from the storage buffer
//     return output;
// }

VertOutput main(VertInput input)
{
    VertOutput output;

    float3 pos = input._pos;

    // center cube around origin (currently 0→1)
    pos -= float3(0.5f, 0.5f, 0.5f);

    {
        // move it forward so it's in front of camera
        pos.z += _view_offset.x;
        pos.y += _view_offset.y;
        pos.x += _view_offset.z;
        // simple perspective projection
        float f = 1.0f; // tweak this (bigger = more zoom)
        output._pos = float4(
            pos.x * f,
            pos.y * f,
            pos.z,
            pos.z
        );
    }

    {
        // Transform directly to clip space
        // output._pos = mul(float4(pos,1), _view_projection);
    }
    return output;
}