/**
 * @file Brdf.hlsli
 * @brief PBRで、光1つぶんの反射を出す式
 */
#ifndef BRDF_HLSLI
#define BRDF_HLSLI

static const float PI = 3.14159265f;

/**
 * @brief GGXの法線分布
 */
float DistributionGgx(float NdotH, float alpha)
{
	float alphaSquared = alpha * alpha;
	float denominator  = NdotH * NdotH * (alphaSquared - 1.0f) + 1.0f;
	return alphaSquared / (PI * denominator * denominator);
}

/**
 * @brief Smithの高さ相関の可視項
 * @details 裏面も描く毛ではNdotLとNdotVがどちらも0になり、分母が0になるため下限を置く。
 */
float VisibilitySmithGgxCorrelated(float NdotL, float NdotV, float alpha)
{
	float alphaSquared = alpha * alpha;
	float ggxV         = NdotL * sqrt(NdotV * NdotV * (1.0f - alphaSquared) + alphaSquared);
	float ggxL         = NdotV * sqrt(NdotL * NdotL * (1.0f - alphaSquared) + alphaSquared);
	return 0.5f / max(ggxV + ggxL, 1e-5f);
}

/**
 * @brief Schlickのフレネル
 */
float3 FresnelSchlick(float3 f0, float VdotH)
{
	return f0 + (1.0f - f0) * pow(1.0f - VdotH, 5.0f);
}

/**
 * @brief 点光源の距離による減衰
 */
float CalculatePointLightAttenuation(float distance, float range)
{
	float ratio   = distance / range;
	float falloff = saturate(1.0f - ratio * ratio * ratio * ratio);
	return falloff * falloff / max(distance * distance, 1e-4f);
}

/**
 * @brief 光1つから受けて、カメラへ返る割合を出す
 * @details 物理の式の全体にπを掛けておく。
 * 明るさ1の光を真上から当てた白い面が前と同じ真っ白に写り、光の値を今のまま使えるため。
 */
float3 CalculatePbrReflection(float3 baseColor, float metallic, float roughness, float NdotL, float NdotV, float NdotH, float VdotH)
{
	float  alpha        = roughness * roughness;
	float3 f0           = lerp(float3(0.04f, 0.04f, 0.04f), baseColor, metallic);
	float3 diffuseColor = baseColor * (1.0f - metallic);

	float3 fresnel      = FresnelSchlick(f0, VdotH);
	float  distribution = DistributionGgx(NdotH, alpha);
	float  visibility   = VisibilitySmithGgxCorrelated(NdotL, NdotV, alpha);

	return ((1.0f - fresnel) * diffuseColor + PI * distribution * visibility * fresnel) * NdotL;
}

#endif // BRDF_HLSLI
