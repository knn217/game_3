struct Input
{
    float3 _pos : POSITION0;
    uint   _color_id : _COLOR0;
};

struct Output
{
    float4 _color : _COLOR0;
    float4 _pos : SV_Position;
};

Output main(Input input)
{
    Output output;
    switch(input._color_id)
    {
    case 0: {
        output._color = float4(0.0f, 1.0f, 0.0f, 1.0f);
    } break;
    case 1: {
        output._color = float4(1.0f, 0.0f, 0.0f, 1.0f);
    } break;
    case 2: {
        output._color = float4(0.0f, 0.0f, 1.0f, 1.0f);
    } break;
    }
    output._pos = float4(input._pos, 1.0f); // green color from pos data
    // output._color = float4((float)input._color_id, 0.0f, 0.0f, 1.0f); // red color from color data
    return output;
}