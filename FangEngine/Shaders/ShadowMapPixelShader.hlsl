/**
 * @file ShadowMapPixelShader.hlsl
 * @brief MASKのメッシュの抜ける所を、シャドウマップに描かないピクセルシェーダー
 */
#include "Material.hlsli"
#include "ShadowMap.hlsli"

Texture2D alphaTexture : register(t1);
SamplerState textureSampler : register(s0);

void main(VertexOutput input)
{
	// 本描画と同じしきい値で抜くため、毛の影が体の毛と合う
	float alphaMask = alphaTexture.Sample(textureSampler, input.secondUv).r;
	clip(alphaMask - ALPHA_MASK_THRESHOLD);
}
