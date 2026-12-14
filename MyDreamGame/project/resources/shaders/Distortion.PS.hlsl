#include "Fullscreen.hlsli"
#include "Distortion.hlsli"

Texture2D<float32_t4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOutput {
    float32_t4 color : SV_TARGET0;
};

// Standalone shockwave distortion pixel shader (pure UV distortion)
PixelShaderOutput main(VertexShaderOutput input) {
    PixelShaderOutput output;

    float2 uvOffset = ComputeDistortionOffset(input.texcoord);
    float2 distortedUv = clamp(input.texcoord - uvOffset, float2(0.001f, 0.001f), float2(0.999f, 0.999f));

    output.color = gTexture.Sample(gSampler, distortedUv);
    return output;
}
