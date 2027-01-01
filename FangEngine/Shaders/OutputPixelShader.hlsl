/**
 * @file OutputPixelShader.hlsl
 * @brief シーンの絵を、そのまま写すピクセルシェーダー
 */

// FullScreenVertexShader.hlslが出す並びと同じにする
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD0;
};

Texture2D sceneTexture : register(t0);

float4 main(VertexOutput input) : SV_TARGET
{
	// ピクセルの位置ちょうどを読むため、サンプラーは使わない
	return sceneTexture.Load(int3(input.position.xy, 0));
}
