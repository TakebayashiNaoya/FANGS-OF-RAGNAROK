/**
 * @file DeferredLightingPixelShader.hlsl
 * @brief Gバッファと深度とシャドウマップを読み、ライトを当てるピクセルシェーダー
 */
#include "ColorSpace.hlsli"
#include "GBuffer.hlsli"
#include "Lighting.hlsli"
#include "PositionReconstruction.hlsli"
#include "Shadow.hlsli"

// FullScreenVertexShader.hlslが出す並びと同じにする
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD0;
};

cbuffer CameraConstants : register(b0)
{
	row_major float4x4 inverseViewProjection;
};

Texture2D        gBufferTexture0 : register(t0);
Texture2D        gBufferTexture1 : register(t1);
Texture2D        gBufferTexture2 : register(t2);
Texture2D<float> depthTexture    : register(t3);

float4 main(VertexOutput input) : SV_TARGET
{
	int3  pixel = int3(input.position.xy, 0);
	float depth = depthTexture.Load(pixel);

	// モデルを描いていない所は、クリアした色を残す
	if (depth == 1.0f) discard;

	Surface surface = DecodeGBuffer(gBufferTexture0.Load(pixel), gBufferTexture1.Load(pixel), gBufferTexture2.Load(pixel));
	// 8bitに丸めると下限の0.045が0.043になるため、もう一度切る
	surface.roughness = max(surface.roughness, MIN_ROUGHNESS);

	float3 worldPosition = ReconstructWorldPosition(input.uv, depth, inverseViewProjection);
	float  shadowRate    = CalculateShadowRate(worldPosition, surface.normal, -lightDirection, length(cameraPosition - worldPosition));
	float3 color         = CalculateLighting(surface, worldPosition, shadowRate);
	return float4(LinearToSrgb(color), 1.0f);
}
