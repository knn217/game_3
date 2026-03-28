struct VSOutput {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

VSOutput main(uint id : SV_VertexID) {
    VSOutput output;
    // This trick generates a full-screen triangle using only the vertex ID
    // No vertex buffer or input layout required!
    output.uv = float2((id << 1) & 2, id & 2);
    output.pos = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return output;
}