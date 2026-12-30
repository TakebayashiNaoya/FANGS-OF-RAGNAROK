/**
 * @file ShadowMapVertexShader.hlsl
 * @brief 骨のないモデルを、ライトから見た位置へ写す頂点シェーダー
 */
#include "ShadowMap.hlsli"

struct VertexInput
{
	float3 position : POSITION;
	float2 secondUv : TEXCOORD1;
};

VertexOutput main(VertexInput input)
{
	VertexOutput output;
	output.position = mul(mul(float4(input.position, 1.0f), world), lightViewProjection);
	output.secondUv = input.secondUv;
	return output;
}
