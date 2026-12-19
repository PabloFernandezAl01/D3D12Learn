struct PhongMaterialData
{
    float4 diffuseColour;
    float Kd;
    float Ks;
    float shininess;
    bool hasDiffuseTex;
};

cbuffer PerInstance : register(b1)
{
    float4x4 modelMat;
    float4x4 normalMat;
    PhongMaterialData material;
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
    // Ambient: COLORambient * COLORdiffuse
    float4 diffuseColor = material.hasDiffuseTex ? colourTex.Sample(colourSamp, texCoord) * material.diffuseColour : material.diffuseColour;
    float3 ambient = ambientColour * diffuseColor.rgb;
    
    // Diffuse: Kd * COLORdiffuse * COLORlight * (-N*L)
    float3 N = normalize(normal);
    float3 L = normalize(lightDirection);
    float diffuseFactor = max(-dot(N, L), 0.0f);
    float3 diffuse = material.Kd * diffuseColor.rgb * lightColour * diffuseFactor;
    
    // Specular: Hs * COLORlight * (V*R)^n
    float3 V = normalize(cameraPosition - worldPos);
    float3 R = reflect(L, N);
    float specularFactor = pow(max(dot(V, R), 0.0f), material.shininess);
    float3 specular = material.Ks * lightColour * specularFactor;
    
    if (diffuseFactor == 0.0f)
        specular = 0.0f;
    
    return float4(ambient + diffuse + specular, diffuseColor.a);
}