struct PBRPhongMaterialData
{
    float4 diffuseColour;
    float3 specularColour;
    float shininess;
    bool hasDiffuseTex;
};

cbuffer PerInstance : register(b1)
{
    float4x4 modelMat;
    float4x4 normalMat;
    PBRPhongMaterialData material;
};

cbuffer PerFrame : register(b2)
{
    float3 lightDirection;
    float pad0;

    float3 lightColour;
    float pad1;

    float3 ambientColour;
    float pad2;

    float3 cameraPosition;
    float pad3;
};

Texture2D colourTex : register(t0);
SamplerState colourSamp : register(s0);

float4 main(float3 worldPos : POSITION, float3 normal : NORMAL, float2 texCoord : TEXCOORD, float4 position : SV_POSITION) : SV_TARGET
{
    const float PI = 3.14159265359f;

    // Obtain the diffuse color
    float4 diffuseColor = material.hasDiffuseTex ? colourTex.Sample(colourSamp, texCoord) * material.diffuseColour : material.diffuseColour;

    // Obtain needed variables
        // NOTE: Saturate is a clamp between 0 and 1
    float3 N = normalize(normal);
    float3 L = -normalize(lightDirection);
    float3 V = normalize(cameraPosition - worldPos);
    float3 R = reflect(-L, N);
    float NdotL = saturate(dot(N, L));
    float VdotR = saturate(dot(V, R));

    // Fresnel-Schlick approximation
    float3 F0 = saturate(material.specularColour);
    float3 fresnel = F0 + (1.0f - F0) * pow(1.0f - NdotL, 5.0f);

    // Normalized Lambert BRDF with diffuse energy attenuation
    float maxF0 = max(F0.r, max(F0.g, F0.b));
    float3 diffuseBRDF = diffuseColor.rgb * (1.0f - maxF0) / PI;

    // Normalized Phong BRDF with Fresnel
    float shininess = material.shininess;
    float3 specularBRDF = ((shininess + 2.0f) / (2.0f * PI)) * fresnel * pow(VdotR, shininess);

    // Final rendering ecuation calculation
    float3 directLighting = (diffuseBRDF + specularBRDF) * lightColour * NdotL;
    float3 ambient = ambientColour * diffuseColor.rgb;

    return float4(ambient + directLighting, diffuseColor.a);
}
