#include "Particle.hlsli"

struct PixelShaderInput {
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float4 color : COLOR0;
};

ConstantBuffer<Material> gMaterial : register(b0);
Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

// Pixel shader that renders a crisp, solid circle mask in UV space
float4 main(PixelShaderInput input) : SV_TARGET {
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);

    // Distance from UV center (0.5, 0.5)
    float2 uvOffset = transformedUV.xy - float2(0.5f, 0.5f);
    float dist = length(uvOffset);

    // Crisp anti-aliased circle edge
    float edgeSoftness = 0.02f;
    float circleMask = 1.0f - smoothstep(0.48f - edgeSoftness, 0.48f, dist);

    float4 outputColor = gMaterial.color * textureColor * input.color;
    outputColor.a *= circleMask;

    if (outputColor.a <= 0.001f) {
        discard;
    }

    return outputColor;
}
