#include "shader.hlsl"

struct VertOutput 
{
    // 1. POSITION (Mandatory)
    float4 _pos      : SV_Position;

    // 2. TEXTURE MAPPING
    float2 _uv       : TEXCOORD0;
    
    // 3. LIGHTING DATA
    // float3 _normal   : NORMAL;      // The direction the surface faces
    // float3 _tangent  : TANGENT;     // Used for Normal Mapping (bumps/detail)
    
    // 4. COLOR & TINT
    // float4 _color    : COLOR0;
    
    // 5. WORLD DATA (For advanced lighting)
    // float3 _world_pos : TEXCOORD1;   // Raw 3D position in the world
};

VertOutput main(uint id : SV_VertexID) {
    VertOutput output;
    // This trick generates a full-screen triangle using only the vertex ID
    // No vertex buffer or input layout required!
    output._uv = float2((id << 1) & 2, id & 2);
    output._pos = float4(output._uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return output;
}