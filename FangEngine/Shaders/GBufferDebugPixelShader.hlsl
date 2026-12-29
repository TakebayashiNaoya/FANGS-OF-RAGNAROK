/**
 * @file GBufferDebugPixelShader.hlsl
 * @brief Gバッファの成分を1つ選んで色にするピクセルシェーダー
 */
#include "ColorSpace.hlsli"
#include "GBuffer.hlsli"

// GBufferDebugPass.hのEnGBufferDebugChannelと同じ番号にする
#define CHANNEL_BASE_COLOR 1
#define CHANNEL_NORMAL     2
#define CHANNEL_METALLIC   3
#define CHANNEL_ROUGHNESS  4
#define CHANNEL_DEPTH      5

// DeferredLightingVertexShader.hlslが出す並びと同じにする
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD0;
};

cbuffer DebugConstants : register(b0)
{
	uint  channel;
	float nearClip;
	float farClip;
};

Texture2D        gBufferTexture0 : register(t0);
Texture2D        gBufferTexture1 : register(t1);
Texture2D        gBufferTexture2 : register(t2);
Texture2D<float> depthTexture    : register(t3);

float4 main(VertexOutput input) : SV_TARGET
{
	int3  pixel = int3(input.position.xy, 0);
	float depth = depthTexture.Load(pixel);

	// モデルを描いていない所は黒にする
	if (depth == 1.0f) return float4(0.0f, 0.0f, 0.0f, 1.0f);

	Surface surface = DecodeGBuffer(gBufferTexture0.Load(pixel), gBufferTexture1.Load(pixel), gBufferTexture2.Load(pixel));

	float3 color = 0.0f;
	if (channel == CHANNEL_BASE_COLOR) {
		color = LinearToSrgb(surface.baseColor);
	}
	else if (channel == CHANNEL_NORMAL) {
		color = surface.normal * 0.5f + 0.5f;
	}
	else if (channel == CHANNEL_METALLIC) {
		color = surface.metallic;
	}
	else if (channel == CHANNEL_ROUGHNESS) {
		color = surface.roughness;
	}
	else if (channel == CHANNEL_DEPTH) {
		// 深度のままだと、近くの物以外ほぼ白になるため、カメラからの距離に直す
		float viewDepth = nearClip * farClip / (farClip - depth * (farClip - nearClip));
		color = saturate((viewDepth - nearClip) / (farClip - nearClip));
	}
	return float4(color, 1.0f);
}
