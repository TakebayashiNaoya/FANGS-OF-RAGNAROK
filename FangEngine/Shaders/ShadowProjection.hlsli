/**
 * @file ShadowProjection.hlsli
 * @brief ワールドの位置をシャドウマップへ写す計算と、読んだ値の混ぜ方
 * @details C++のテストからも読むため、スウィズルを使わない。
 */
#ifndef SHADOW_PROJECTION_HLSLI
#define SHADOW_PROJECTION_HLSLI

// ShadowSettings.hのMAX_SHADOW_CASCADE_COUNTと同じにする
static const int MAX_SHADOW_CASCADE_COUNT = 4;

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

/**
 * @brief カスケードを混ぜる重みを出す。写す範囲の端で0、帯の内側で1になる
 */
float CalculateBlendWeight(float edgeDistance, float filterWidth, float blendBandRatio)
{
	// PCFが範囲の外を読まないよう、読む幅だけ内側を端とみなす
	float insideDistance = edgeDistance - filterWidth;
	float weight         = insideDistance > 0.0f ? 1.0f : 0.0f;
	if (blendBandRatio > 0.0f)
	{
		// uvの0.5が球の半径に当たる
		weight = saturate(insideDistance / (0.5f * blendBandRatio));
	}
	return weight;
}

/**
 * @brief カスケードごとに読んだ割合を、重みで1つに混ぜる。重みが0のカスケードは使わない
 */
float BlendCascadeRates(float rates[MAX_SHADOW_CASCADE_COUNT], float weights[MAX_SHADOW_CASCADE_COUNT])
{
	// 帯が重なっても切り替わる所で値が飛ばないよう、粗い方から順に混ぜる
	float blendedRate = 1.0f;
	bool  hasCoarser  = false;
	for (int i = MAX_SHADOW_CASCADE_COUNT - 1; i >= 0; --i)
	{
		if (weights[i] > 0.0f)
		{
			// 混ぜる相手がなければ、そのまま使う
			blendedRate = hasCoarser ? lerp(blendedRate, rates[i], weights[i]) : rates[i];
			hasCoarser  = true;
		}
	}
	return blendedRate;
}

/**
 * @brief 影の濃さを出す。薄くし始める距離で1、影の距離で0になる
 */
float CalculateShadowFade(float distanceFromCamera, float fadeStartDistance, float endDistance)
{
	return 1.0f - saturate((distanceFromCamera - fadeStartDistance) / (endDistance - fadeStartDistance));
}

#endif // SHADOW_PROJECTION_HLSLI
