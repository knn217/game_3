cbuffer SceneData : register(b0, space3)
{
    float2 _res;
    float  _time;
    float  _padding; // Maintain 16-byte alignment
};

float4 main(float4 screenPos : SV_Position) : SV_Target {
    float2 uv = screenPos.xy / _res.xy; 

    return float4(uv.x, uv.y, _time, 1.0);
}

