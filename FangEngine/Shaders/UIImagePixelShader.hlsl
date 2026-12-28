/**
 * @file UIImagePixelShader.hlsl
 * @brief UIのQuadにテクスチャを貼り、色を掛けるピクセルシェーダー
 */
#include "ColorSpace.hlsli"

struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD;
	float4 color    : COLOR;
};

Texture2D    imageTexture   : register(t0);
SamplerState textureSampler : register(s0);

float4 main(VertexOutput input) : SV_TARGET
{
	// _SRGBのテクスチャは線形に直して読まれるため、sRGBに戻してから色を掛ける。画像編集ソフトで見た色と同じにするため
	float4 texel = imageTexture.Sample(textureSampler, input.uv);
	return float4(LinearToSrgb(texel.rgb), texel.a) * input.color;
}
