struct VSOutput
{
    float4 Position : SV_POSITION;
    [[vk::location(0)]] float3 Color : COLOR0;
};

VSOutput main(uint vertexID : SV_VertexID)
{
    VSOutput output;

    const float3 positions[3] =
    {
        float3( 0.0,  0.5, 0.0),  // Top
        float3(-0.5, -0.5, 0.0),  // Bottom left
        float3( 0.5, -0.5, 0.0)   // Bottom right
    };

    const float3 colors[3] =
    {
        float3(1.0, 0.0, 0.0),    // Red
        float3(0.0, 1.0, 0.0),    // Green
        float3(0.0, 0.0, 1.0)     // Blue
    };

    output.Position = float4(positions[vertexID], 1.0);
    output.Color = colors[vertexID];

    return output;
}