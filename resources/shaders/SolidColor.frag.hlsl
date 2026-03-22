float4 main(float4 screenPos : SV_Position) : SV_Target {
    // iResolution would be passed from your C++ app as a Constant Buffer
    float2 iResolution = float2(1280, 720);
    float2 uv = screenPos.xy / iResolution.xy; 

    // Mapping: Red = X-axis, Green = Y-axis, Blue = 0
    return float4(uv.x, uv.y, 0.0, 1.0);
}

