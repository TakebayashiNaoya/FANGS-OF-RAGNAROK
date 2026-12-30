/**
 * @file SkinnedModelVertexShader.hlsl
 * @brief 骨で動かすモデルの頂点シェーダー
 */
#include "Skinning.hlsli"

struct VertexInput
{
	float3 position    : POSITION;
	float3 normal      : NORMAL;
	float2 uv          : TEXCOORD0;
	float2 secondUv    : TEXCOORD1;
	float4 tangent     : TANGENT;
	uint4  boneIndices : BLENDINDICES;
	float4 boneWeights : BLENDWEIGHT;
};

// ModelSurface.hlsliが受け取る並びと同じにする
struct VertexOutput
{
	float4 position      : SV_POSITION;
	float3 worldNormal   : NORMAL;
	float2 uv            : TEXCOORD0;
	float2 secondUv      : TEXCOORD1;
	float4 worldTangent  : TANGENT;
	float3 worldPosition : TEXCOORD2;
};

cbuffer ObjectConstants : register(b0)
{
	row_major float4x4 worldViewProjection;
	row_major float4x4 world;
};

VertexOutput main(VertexInput input)
{
	// 4本の骨の行列を重みで混ぜ、頂点をモデルの空間で動かしてから、いつもの行列を掛ける
	float4x4 skin = CalculateSkinMatrix(input.boneIndices, input.boneWeights);
	float4 skinnedPosition = mul(float4(input.position, 1.0f), skin);
	float3 skinnedNormal   = mul(input.normal, (float3x3)skin);
	float3 skinnedTangent  = mul(input.tangent.xyz, (float3x3)skin);

	VertexOutput output;
	output.position      = mul(skinnedPosition, worldViewProjection);
	output.worldNormal   = mul(skinnedNormal, (float3x3)world);
	output.uv            = input.uv;
	output.secondUv      = input.secondUv;
	output.worldTangent  = float4(mul(skinnedTangent, (float3x3)world), input.tangent.w);
	output.worldPosition = mul(skinnedPosition, world).xyz;
	return output;
}
