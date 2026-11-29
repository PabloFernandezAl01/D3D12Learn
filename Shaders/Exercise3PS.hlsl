struct VSOutput
{
    float4 position : SV_POSITION;
    float3 color : COLOR0;
};

float4 main(VSOutput input) : SV_TARGET
{
    const float cellSize = 12.0;
    float2 fromCenter = frac(input.position.xy / cellSize) - 0.5;

    float brightness = dot(input.color, float3(0.21, 0.72, 0.07));
    float radius = lerp(0.16, 0.42, brightness);

    float ink = 1.0 - smoothstep(radius - 0.05, radius + 0.05,
                                length(fromCenter));
    return float4(input.color * lerp(0.15, 1.0, ink), 1.0);
}
