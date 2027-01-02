/**
 * @file ForwardPixelShader.hlsl
 * @brief モデルをフォワードで描くピクセルシェーダー
 */
#include "ColorSpace.hlsli"
#include "Lighting.hlsli"
#include "ModelSurface.hlsli"

float4 main(VertexOutput input) : SV_TARGET
{
	float   alpha;
	Surface surface = SampleSurface(input, alpha);
	float3  color   = CalculateLighting(surface, input.worldPosition, 1.0f); // フォワードの物は影を受けない

	// 不透明のパイプラインステートは混ぜないため、Aは半透明のときだけ効く
	return float4(LinearToSrgb(color), alpha);
}
