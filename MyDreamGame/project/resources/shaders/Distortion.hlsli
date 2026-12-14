#ifndef DISTORTION_HLSLI
#define DISTORTION_HLSLI

static const int kMaxDistortionWaves = 4;

// Single radial shockwave distortion wave parameters
struct DistortionWave {
    float2 center;      // Center position in UV space [0.0, 1.0]
    float radius;       // Current ring radius in aspect-corrected UV space
    float thickness;    // Half-width of the distortion ring

    float strength;     // UV displacement strength
    float3 padding;     // 16-byte alignment padding
};

// Constant buffer for screen-space shockwave distortion (register b2)
struct DistortionParams {
    int activeCount;    // Number of active distortion waves
    float aspectRatio;  // Viewport aspect ratio (width / height)
    float2 padding;     // 16-byte alignment padding
    DistortionWave waves[kMaxDistortionWaves];
};

ConstantBuffer<DistortionParams> gDistortionParams : register(b2);

// Compute accumulated radial UV offset for all active waves
float2 ComputeDistortionOffset(float2 uv) {
    float2 totalOffset = float2(0.0f, 0.0f);

    if (gDistortionParams.activeCount <= 0) {
        return totalOffset;
    }

    float safeAspect = max(gDistortionParams.aspectRatio, 0.0001f);
    int count = min(gDistortionParams.activeCount, kMaxDistortionWaves);

    for (int i = 0; i < count; ++i) {
        DistortionWave wave = gDistortionParams.waves[i];
        if (abs(wave.strength) <= 0.00001f) {
            continue;
        }

        float2 diff = uv - wave.center;
        float2 aspectDiff = float2(diff.x * safeAspect, diff.y);
        float dist = length(aspectDiff);

        float halfWidth = max(wave.thickness, 0.0001f);
        float ringDist = dist - wave.radius;

        if (abs(ringDist) < halfWidth && dist > 0.0001f) {
            float t = saturate(1.0f - abs(ringDist) / halfWidth);
            // Smooth cubic bell curve around the shockwave ring
            float envelope = t * t * (3.0f - 2.0f * t);

            float2 dirUniform = aspectDiff / dist;
            float2 dirUv = float2(dirUniform.x / safeAspect, dirUniform.y);
            totalOffset += dirUv * (envelope * wave.strength);
        }
    }

    return totalOffset;
}

#endif // DISTORTION_HLSLI
