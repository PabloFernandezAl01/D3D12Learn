cbuffer Transforms : register(b0)
{
    float4x4 mvp;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float3 color : COLOR0;
};

VSOutput main(float3 pos : MY_POSITION, float3 color : COLOR0)
{
    VSOutput output;
    output.position = mul(float4(pos, 1.0), mvp);
    output.color = color;
    return output;
}
