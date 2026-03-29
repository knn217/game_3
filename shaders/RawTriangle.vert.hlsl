#include "shader.hlsl"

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

VertOutput main(VertInput input) {
    VertOutput output;
    output._pos = float4(input._pos, 1.0f);
    output._color = Colors[input._color_id]._color_rgba; // Query color from the storage buffer
    return output;
}