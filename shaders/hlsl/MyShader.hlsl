struct VSInput
{
    float3 pos : POSITION0;
    float4 color : COLOR0;

    
};
struct VSOutput
{
    float4 pos : SV_Position;
    float4 color : COLOR0;
};

VSOutput vertMain(VSInput input)
{
    VSOutput output;
    output.pos = float4(input.pos, 1.0);
    output.color = input.color;
    return output;

}

struct FSOutput
{
    float4 color : SV_Target;
};
FSOutput fragMain(VSOutput input)
{
    
    FSOutput output;
    output.color = input.color;
    return output;
}