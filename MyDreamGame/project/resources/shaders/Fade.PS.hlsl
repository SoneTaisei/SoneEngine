#include "Fullscreen.hlsli"

// Constant buffer for screen fade/transition rendering (16-byte aligned)
struct FadeParams {
    float4 color;        // Base fade color (RGBA)
    float4 edgeColor;    // Highlight edge color (RGBA, alpha controls edge glow intensity)

    float progress;      // Normalized progress: 0.0 = transparent (open), 1.0 = fully covered (closed)
    int fadeType;        // 0: SolidColor, 1: Iris, 2: Wipe, 3: ClockWipe, 4: BlockDissolve
    float smoothness;    // Edge feather width
    float aspectRatio;   // Screen aspect ratio (width / height)

    float2 center;       // Reference center UV [0.0, 1.0] for Iris / ClockWipe
    float angleDeg;      // Wipe direction angle in degrees (or Clock start angle)
    float patternScale;  // Grid density for BlockDissolve

    float edgeWidth;     // Width of glowing edge transition
    float3 padding;      // Padding to 16-byte boundary
};
ConstantBuffer<FadeParams> gFadeParams : register(b0);

struct PixelShaderOutput {
    float32_t4 color : SV_TARGET0;
};

static const float kPi = 3.14159265359f;

// Deterministic 2D hash returning value in [0.0, 1.0]
float Hash21(float2 p) {
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

// Compute signed distance-like normalized threshold value in [0.0, 1.0]
// Returns a value 'v' where pixels with v <= threshold are covered.
float ComputeMaskValue(float2 uv, int fadeType, float aspectRatio, float2 center, float angleDeg, float patternScale) {
    if (fadeType == 1) {
        // Iris: Distance from center with aspect ratio correction, normalized by furthest screen corner
        float2 diff = uv - center;
        diff.x *= aspectRatio;
        float dist = length(diff);

        // Compute maximum distance to any of the 4 screen corners
        float2 c0 = float2(0.0f, 0.0f) - center; c0.x *= aspectRatio;
        float2 c1 = float2(1.0f, 0.0f) - center; c1.x *= aspectRatio;
        float2 c2 = float2(0.0f, 1.0f) - center; c2.x *= aspectRatio;
        float2 c3 = float2(1.0f, 1.0f) - center; c3.x *= aspectRatio;
        float maxDist = max(max(length(c0), length(c1)), max(length(c2), length(c3)));
        maxDist = max(maxDist, 0.001f);

        // Outer pixels have smaller value so they close first when progress increases from 0 -> 1
        return saturate(1.0f - (dist / maxDist));
    } else if (fadeType == 2) {
        // Linear Wipe: Project UV onto normalized direction vector
        float rad = angleDeg * (kPi / 180.0f);
        float2 dir = float2(cos(rad), sin(rad));
        float2 centered = uv - float2(0.5f, 0.5f);
        float maxProj = (abs(dir.x) + abs(dir.y)) * 0.5f;
        maxProj = max(maxProj, 0.001f);
        return saturate((dot(centered, dir) + maxProj) / (2.0f * maxProj));
    } else if (fadeType == 3) {
        // Clock Wipe: Angular sweep around center UV
        float2 diff = uv - center;
        diff.x *= aspectRatio;
        float angle = atan2(diff.y, diff.x); // [-pi, pi]
        float startRad = angleDeg * (kPi / 180.0f);
        float rel = fmod(angle - startRad + 4.0f * kPi, 2.0f * kPi);
        return saturate(rel / (2.0f * kPi));
    } else if (fadeType == 4) {
        // Block Dissolve: Procedural grid cells mixed with directional sweep
        float cols = max(patternScale, 2.0f);
        float rows = max(round(cols / max(aspectRatio, 0.1f)), 2.0f);
        float2 cellId = floor(uv * float2(cols, rows));
        float noise = Hash21(cellId);
        float sweep = (uv.x * 0.35f + uv.y * 0.25f);
        return saturate(noise * 0.65f + sweep);
    }
    return 0.0f;
}

PixelShaderOutput main(VertexShaderOutput input) {
    PixelShaderOutput output;

    float progress = gFadeParams.progress;
    if (progress <= 0.0001f) {
        output.color = float4(0.0f, 0.0f, 0.0f, 0.0f);
        return output;
    }

    // Solid color fade
    if (gFadeParams.fadeType == 0) {
        float alpha = saturate(progress) * gFadeParams.color.a;
        output.color = float4(gFadeParams.color.rgb, alpha);
        return output;
    }

    float safeSmooth = max(gFadeParams.smoothness, 0.001f);
    float clampedProgress = saturate(progress);

    // Map progress [0, 1] -> threshold [-safeSmooth, 1 + safeSmooth] so edges are fully open at 0 and fully closed at 1
    float threshold = lerp(-safeSmooth, 1.0f + safeSmooth, clampedProgress);

    float maskVal = ComputeMaskValue(
        input.texcoord,
        gFadeParams.fadeType,
        gFadeParams.aspectRatio,
        gFadeParams.center,
        gFadeParams.angleDeg,
        gFadeParams.patternScale
    );

    // Coverage = 1.0 when maskVal <= threshold
    float coverage = 1.0f - smoothstep(threshold - safeSmooth * 0.5f, threshold + safeSmooth * 0.5f, maskVal);

    // Optional glowing edge highlight around the transition front
    float edgeFactor = 0.0f;
    if (gFadeParams.edgeWidth > 0.0001f && gFadeParams.edgeColor.a > 0.001f && clampedProgress > 0.001f && clampedProgress < 0.999f) {
        float distToFront = abs(maskVal - threshold);
        edgeFactor = (1.0f - smoothstep(0.0f, gFadeParams.edgeWidth, distToFront)) * gFadeParams.edgeColor.a;
    }

    float3 finalRgb = lerp(gFadeParams.color.rgb, gFadeParams.edgeColor.rgb, saturate(edgeFactor));
    float finalAlpha = saturate(max(coverage * gFadeParams.color.a, edgeFactor));

    output.color = float4(finalRgb, finalAlpha);
    return output;
}
