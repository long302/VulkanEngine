struct UniformBuffer
{
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};
struct ObjectData
{
    
};
struct VSInput
{
    float3 pos : POSITION0;
    float4 color : COLOR0;
    float2 texCoord : TEXCOORD0;

};
[[vk::binding(0,0)]]
ConstantBuffer<UniformBuffer> ubo ;
//ConstantBuffer<Materials> materials ;
Sampler2D texture;
struct VSOutput
{
    float4 pos : SV_Position;
    float4 color : COLOR0;
    float2 texCoord: TEXCOORD0;
};

VSOutput vertMain(VSInput input)
{
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(input.pos, 1.0))));
    output.color = input.color;
    output.texCoord = input.texCoord;
    return output;

}

struct FSOutput
{
    float4 color : SV_Target;
};
FSOutput fragMain(VSOutput input)
{

    FSOutput output;
    output.color = texture.Sample(input.texCoord);
    return output;
}