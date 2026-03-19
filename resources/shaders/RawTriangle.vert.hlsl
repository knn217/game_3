StructuredBuffer<float4> Colors : register(t0, space0);

struct Input
{
    float3 _pos : POSITION0;
    uint   _color_id : TEXCOORD0;
};

struct Output
{
    float4 _color : _COLOR0;
    float4 _pos : SV_Position;
};

Output main(Input input)
{
    Output output;
    output._pos = float4(input._pos, 1.0f);
    output._color = Colors[input._color_id]; // Query color from the storage buffer
    return output;
}