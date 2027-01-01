/**
 * @file ModelSurface.hlsli
 * @brief モデルのテクスチャを読み、ピクセルの表面の情報を組む
 * @details フォワードとGバッファのピクセルシェーダーが同じ関数を呼び、どちらで描いても同じ絵にする。
 */
#ifndef MODEL_SURFACE_HLSLI
#define MODEL_SURFACE_HLSLI

#include "Material.hlsli"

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

/**
 * @brief テクスチャを読んで表面の情報を組む
 * @param alpha 半透明で後ろと混ぜる割合
 */
Surface SampleSurface(VertexOutput input, out float alpha)
{
	float4 baseColor = baseColorTexture.Sample(textureSampler, input.uv) * baseColorFactor;

	// 透明度がしきい値未満のピクセルは描かない
	float alphaMask = alphaTexture.Sample(textureSampler, input.secondUv).r;
	clip(alphaMask - ALPHA_MASK_THRESHOLD);
	alpha = alphaMask * baseColor.a;

	float3 normal            = CalculateWorldNormal(input.worldNormal, input.worldTangent, input.uv);
	float4 metallicRoughness = metallicRoughnessTexture.Sample(textureSampler, input.uv);
	return CreateSurface(baseColor.rgb, metallicRoughness, normal);
}

#endif // MODEL_SURFACE_HLSLI
