/**
 * @file ShadowProjection.hlsli
 * @brief ワールドの位置をシャドウマップへ写す計算
 * @details C++のテストからも読むため、スウィズルを使わない。
 */
#ifndef SHADOW_PROJECTION_HLSLI
#define SHADOW_PROJECTION_HLSLI

/**
 * @brief ワールドの位置を、シャドウマップのuv（xとy）と深度（z）にする
 */
float3 ProjectToShadowMap(float3 worldPosition, float4x4 lightViewProjection)
{
	// 平行投影のwはいつも1のため、wで割らない
	float4 clipPosition = mul(float4(worldPosition.x, worldPosition.y, worldPosition.z, 1.0f), lightViewProjection);
	return float3(clipPosition.x * 0.5f + 0.5f, 0.5f - clipPosition.y * 0.5f, clipPosition.z);
}

/**
 * @brief シャドウマップの写す範囲の端までの距離を出す。外なら負になる
 */
float CalculateEdgeDistance(float3 shadowPosition)
{
	// uvと深度はどちらも0～1が球の直径に当たるため、そのまま比べられる
	float edgeU     = min(shadowPosition.x, 1.0f - shadowPosition.x);
	float edgeV     = min(shadowPosition.y, 1.0f - shadowPosition.y);
	float edgeDepth = min(shadowPosition.z, 1.0f - shadowPosition.z);
	return min(min(edgeU, edgeV), edgeDepth);
}

#endif // SHADOW_PROJECTION_HLSLI
