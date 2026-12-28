/**
 * @file ForwardPixelShader.hlsl
 * @brief モデルをフォワードで描くピクセルシェーダー
 */
#include "ColorSpace.hlsli"
#include "Lighting.hlsli"

struct VertexOutput
{
	float4 position      : SV_POSITION;
	float3 worldNormal   : NORMAL;
	float2 uv            : TEXCOORD0;
	float2 secondUv      : TEXCOORD1;
	float4 worldTangent  : TANGENT;
	float3 worldPosition : TEXCOORD2;
};

Texture2D baseColorTexture         : register(t0);
Texture2D alphaTexture             : register(t1);
Texture2D normalTexture            : register(t2);
Texture2D metallicRoughnessTexture : register(t3); // Gがroughness、Bがmetallic

// 異方性でミップを全段使い、UVは繰り返して取る
SamplerState textureSampler : register(s0);

/**
 * @brief 法線マップを読み、ワールドの法線を出す
 */
float3 CalculateWorldNormal(float3 worldNormal, float4 worldTangent, float2 uv)
{
	// 法線マップのxとyを-1～1に戻し、zは長さが1になるように計算する
	float2 normalXY      = normalTexture.Sample(textureSampler, uv).xy * 2.0f - 1.0f;
	float3 tangentNormal = float3(normalXY, sqrt(saturate(1.0f - dot(normalXY, normalXY))));

	// 接線、従法線、法線の3本で、接線空間の法線をワールドへ直す
	// 接線のwは従法線の向きの符号。
	float3 normalizedWorldNormal = normalize(worldNormal);
	float3 tangent               = normalize(worldTangent.xyz);
	float3 bitangent             = cross(normalizedWorldNormal, tangent) * worldTangent.w;
	float3 normal                = normalize(tangentNormal.x * tangent + tangentNormal.y * bitangent + tangentNormal.z * normalizedWorldNormal);

	return normal;
}

float4 main(VertexOutput input) : SV_TARGET
{
	float4 baseColor = baseColorTexture.Sample(textureSampler, input.uv) * baseColorFactor;

	// アルファが0.5未満のピクセルは描かない
	float alpha = alphaTexture.Sample(textureSampler, input.secondUv).r;
	clip(alpha - 0.5f);

	// 素材を組んで光を当てる
	float3  normal            = CalculateWorldNormal(input.worldNormal, input.worldTangent, input.uv);
	float4  metallicRoughness = metallicRoughnessTexture.Sample(textureSampler, input.uv);
	Surface surface           = CreateSurface(baseColor.rgb, metallicRoughness, normal);
	float3  color             = CalculateLighting(surface, input.worldPosition);

	// 不透明のパイプラインステートは混ぜないため、Aは半透明のときだけ効く
	return float4(LinearToSrgb(color), alpha * baseColor.a);
}
