/**
 * @file GBuffer.hlsli
 * @brief 素材をGバッファの形に詰める処理と、戻す処理
 * @details 並びはGBuffer.hのEnGBufferTargetと、GBuffer.cppの形式の表に合わせる。
 */
#ifndef GBUFFER_HLSLI
#define GBUFFER_HLSLI

#include "Material.hlsli"

struct GBufferOutput
{
	float4 target0 : SV_TARGET0; // rgb：ベースカラー
	float4 target1 : SV_TARGET1; // rgb：法線
	float2 target2 : SV_TARGET2; // r：metallic、g：roughness
};

GBufferOutput EncodeGBuffer(Surface surface)
{
	GBufferOutput output;
	output.target0 = float4(surface.baseColor, 1.0f);
	output.target1 = float4((surface.normal + 1.0f) / 2.0f, 0.0f);
	output.target2 = float2(surface.metallic, surface.roughness);
	return output;
}

Surface DecodeGBuffer(float4 target0, float4 target1, float4 target2)
{
	Surface surface;
	surface.baseColor = target0.rgb;
	surface.metallic  = target2.r;
	surface.roughness = target2.g;
	surface.normal    = normalize(target1.xyz * 2.0f - 1.0f);
	return surface;
}

#endif // GBUFFER_HLSLI
