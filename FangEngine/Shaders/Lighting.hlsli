/**
 * @file Lighting.hlsli
 * @brief ピクセルの表面の情報に、シーンのライトを当てる
 * @details フォワードとディファードが同じ関数を呼び、どちらで描いても同じ絵にする。
 */
#ifndef LIGHTING_HLSLI
#define LIGHTING_HLSLI

#include "Brdf.hlsli"
#include "Material.hlsli"

// SceneLight.hのMAX_POINT_LIGHT_COUNTと同じにする
#define MAX_POINT_LIGHT_COUNT 16

struct PointLight
{
	float3 position;
	float  range;
	float3 color; // 強さを含む
};

cbuffer LightConstants : register(b2)
{
	float3     lightDirection; // 光が進む向き
	float3     directionLightColor;
	float3     ambientLightColor;
	float3     cameraPosition;
	uint       pointLightCount;
	PointLight pointLights[MAX_POINT_LIGHT_COUNT];
};

/**
 * @brief 光1つから受けた色を出す
 */
float3 CalculateLightContribution(Surface surface, float3 toCamera, float3 toLight)
{
	// カメラと光が真逆を向くと和が0になり、normalizeが0除算になるため下限を置く
	float3 halfVector = toCamera + toLight;
	halfVector *= rsqrt(max(dot(halfVector, halfVector), 1e-8f));

	float NdotL = saturate(dot(surface.normal, toLight));
	float NdotV = saturate(dot(surface.normal, toCamera));
	float NdotH = saturate(dot(surface.normal, halfVector));
	float VdotH = saturate(dot(toCamera, halfVector));
	return CalculatePbrReflection(surface.baseColor, surface.metallic, surface.roughness, NdotL, NdotV, NdotH, VdotH);
}

/**
 * @brief 平行光、点光源、環境光を当てた線形の色を出す
 * @param directionLightRate 平行光が届く割合（0～1）。影の中は0
 */
float3 CalculateLighting(Surface surface, float3 worldPosition, float directionLightRate)
{
	float3 toCamera = normalize(cameraPosition - worldPosition);

	// 環境光
	// 一定の色の環境では、拡散と鏡面の和がほぼベースカラーになるため、metallicで減らさない。
	float3 color = ambientLightColor * surface.baseColor;

	// 平行光
	color += CalculateLightContribution(surface, toCamera, -lightDirection) * directionLightColor * directionLightRate;

	// 点光源
	for (uint pointLightIndex = 0; pointLightIndex < pointLightCount; ++pointLightIndex)
	{
		PointLight pointLight  = pointLights[pointLightIndex];
		float3     toLight     = pointLight.position - worldPosition;
		float      distance    = length(toLight);
		float      attenuation = CalculatePointLightAttenuation(distance, pointLight.range);
		color += CalculateLightContribution(surface, toCamera, toLight / max(distance, 1e-4f)) * pointLight.color * attenuation;
	}

	return color;
}

#endif // LIGHTING_HLSLI
