struct Input
{
    float3 _pos : POSITION0;
    float3 _color : _COLOR0;
};

struct Output
{
    float4 _color : _COLOR0;
    float4 _pos : SV_Position;
};

Output main(Input input)
{
    Output output;
    output._pos = float4(input._pos, 1.0f); // green color from pos data
    output._color = float4(input._color, 1.0f); // red color from color data
    return output;
}