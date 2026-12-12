struct VertexShaderInput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

struct VertexShaderOutput {
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};

cbuffer gTransformationMatrix : register(b1) {
    float4x4 WVP;
    float4x4 World;
};

VertexShaderOutput main(VertexShaderInput input) {
    VertexShaderOutput output;
    // Sprites do not require lighting; apply only the WVP matrix
    output.position = mul(input.position, WVP);
    output.texcoord = input.texcoord;
    return output;
}