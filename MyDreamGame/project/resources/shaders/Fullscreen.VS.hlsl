#include "Fullscreen.hlsli"

static const uint32_t kNumVertex = 3;

static const float32_t4 kPositions[kNumVertex] =
{
    { -1.0f, 1.0f, 0.0f, 1.0f }, // Top-left
    { 3.0f, 1.0f, 0.0f, 1.0f }, // Top-right
    { -1.0f, -3.0f, 0.0f, 1.0f }, // Bottom-left
};

static const float32_t2 kTexcoords[kNumVertex] =
{
    { 0.0f, 0.0f }, // Top-left
    { 2.0f, 0.0f }, // Top-right
    { 0.0f, 2.0f }, // Bottom-left
};

VertexShaderOutput main(uint32_t vertexId : SV_VertexID)
{
    VertexShaderOutput output;
    output.position = kPositions[vertexId];
    output.texcoord = kTexcoords[vertexId];
    return output;
}