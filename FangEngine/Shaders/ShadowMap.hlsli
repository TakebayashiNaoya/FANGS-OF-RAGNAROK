/**
 * @file ShadowMap.hlsli
 * @brief シャドウマップに描くシェーダーが共有する定数と、頂点シェーダーの出力
 */
#ifndef SHADOW_MAP_HLSLI
#define SHADOW_MAP_HLSLI

// ModelDrawerが書いた物ごとの行列を、同じ並びで読む
cbuffer ObjectConstants : register(b0)
{
	row_major float4x4 worldViewProjection;
	row_major float4x4 world;
};

// カスケードごとに替える、ライトのビュー射影行列
cbuffer LightViewProjectionConstants : register(b1)
{
	row_major float4x4 lightViewProjection;
};

struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 secondUv : TEXCOORD1;
};

#endif // SHADOW_MAP_HLSLI
