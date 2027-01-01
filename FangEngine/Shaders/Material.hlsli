/**
 * @file Material.hlsli
 * @brief テクスチャで読んだ値から、ピクセルの表面の情報を組む
 */
#ifndef MATERIAL_HLSLI
#define MATERIAL_HLSLI

cbuffer MaterialConstants : register(b1)
{
	float4 baseColorFactor;
	float  metallic;
	float  roughness;
	float  metallicOffset;  // 物ごとに足す補正
	float  roughnessOffset; // 物ごとに足す補正
};

// 0だとGGXの割り算が0除算になるため、下限を置く
static const float MIN_ROUGHNESS = 0.045f;

// これより透明なMASKのピクセルは描かない。本描画と影で同じ値を使う
static const float ALPHA_MASK_THRESHOLD = 0.5f;

struct Surface
{
	float3 baseColor;
	float  metallic;
	float  roughness;
	float3 normal;
};

/**
 * @brief 係数とオフセットを当てて、ピクセルの表面の情報を組む
 */
Surface CreateSurface(float3 baseColor, float4 metallicRoughness, float3 normal)
{
	Surface surface;
	surface.baseColor = baseColor;
	surface.metallic  = saturate(metallic * metallicRoughness.b + metallicOffset);
	surface.roughness = max(saturate(roughness * metallicRoughness.g + roughnessOffset), MIN_ROUGHNESS);
	surface.normal    = normal;
	return surface;
}

#endif // MATERIAL_HLSLI
