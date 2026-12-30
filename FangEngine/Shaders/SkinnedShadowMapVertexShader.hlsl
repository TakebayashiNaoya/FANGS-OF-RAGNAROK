/**
 * @file SkinnedShadowMapVertexShader.hlsl
 * @brief 骨で動かすモデルを、ライトから見た位置へ写す頂点シェーダー
 */
#include "ShadowMap.hlsli"
#include "Skinning.hlsli"

struct VertexInput
{
	float3 position    : POSITION;
	float2 secondUv    : TEXCOORD1;
	uint4  boneIndices : BLENDINDICES;
	float4 boneWeights : BLENDWEIGHT;
};

VertexOutput main(VertexInput input)
{
	float4x4 skin = CalculateSkinMatrix(input.boneIndices, input.boneWeights);
	float4 skinnedPosition = mul(float4(input.position, 1.0f), skin);

	VertexOutput output;
	output.position = mul(mul(skinnedPosition, world), lightViewProjection);
	output.secondUv = input.secondUv;
	return output;
}
