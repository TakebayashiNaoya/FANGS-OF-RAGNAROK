/**
 * @file UIImagePixelShader.hlsl
 * @brief UIのQuadにテクスチャを貼り、色を掛けるピクセルシェーダー
 */
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD;
	float4 color    : COLOR;
};

Texture2D    imageTexture   : register(t0);
SamplerState textureSampler : register(s0);

/**
 * @brief 線形空間の色をsRGB空間に変換する
 * @details pow(c, 1/2.2)だと暗い所ほどずれるため、GPUと同じ区分式を使う
 */
float3 LinearToSrgb(float3 linearColor)
{
	linearColor = saturate(linearColor);
	float3 low  = linearColor * 12.92f;
	float3 high = 1.055f * pow(linearColor, 1.0f / 2.4f) - 0.055f;
	return linearColor <= 0.0031308f ? low : high;
}

float4 main(VertexOutput input) : SV_TARGET
{
	// _SRGBのテクスチャは線形に直して読まれるため、sRGBに戻してから色を掛ける。画像編集ソフトで見た色と同じにするため
	float4 texel = imageTexture.Sample(textureSampler, input.uv);
	return float4(LinearToSrgb(texel.rgb), texel.a) * input.color;
}
