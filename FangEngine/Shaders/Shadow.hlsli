/**
 * @file Shadow.hlsli
 * @brief シャドウマップを読み、平行光が届く割合を出す
 */
#ifndef SHADOW_HLSLI
#define SHADOW_HLSLI

#include "ShadowProjection.hlsli"

// ShadowConstants.hと同じ並びにする
cbuffer ShadowConstants : register(b3)
{
	row_major float4x4 lightViewProjections[MAX_SHADOW_CASCADE_COUNT];
	float4             normalOffsets; // カスケードごとの、法線の向きへずらす長さ（m）
	float4             lightOffsets;  // カスケードごとの、ライトの向きへずらす長さ（m）
	uint               cascadeCount;  // 0なら影を付けない
	uint               shadowFilter;  // PCFで読む半径（テクセル）。0なら1回だけ読む
	float              shadowMapTexelSize;
	float              blendBandRatio;          // つなぎ目の帯の幅。球の半径に対する割合
	float              shadowFadeStartDistance; // 影を薄くし始める、カメラからの距離
	float              shadowDistance;
	float              nearBlendStartDistance; // カメラからこの距離までは、1枚目だけを使う
	float              nearBlendEndDistance;   // 1枚目だけの所から、帯の重みへ移し終える距離
};

Texture2DArray<float> shadowMap : register(t4);

SamplerComparisonState linearShadowSampler : register(s0);
SamplerComparisonState pointShadowSampler  : register(s1);

/**
 * @brief 周りのテクセルも深度を比べて平均し、ライトが届く割合を出す
 */
float SampleShadowMap(float3 shadowPosition, uint cascadeIndex)
{
	// 途中でreturnすると、fxcが値の入れ忘れ（X4000）と警告するため、最後に1回だけ返す
	float rate = 0.0f;
	if (shadowFilter == 0)
	{
		rate = shadowMap.SampleCmpLevelZero(pointShadowSampler, float3(shadowPosition.xy, cascadeIndex), shadowPosition.z);
	}
	else
	{
		int radius = (int)shadowFilter;
		for (int y = -radius; y <= radius; ++y)
		{
			for (int x = -radius; x <= radius; ++x)
			{
				float2 uv = shadowPosition.xy + float2(x, y) * shadowMapTexelSize;
				rate += shadowMap.SampleCmpLevelZero(linearShadowSampler, float3(uv, cascadeIndex), shadowPosition.z);
			}
		}

		float width = radius * 2.0f + 1.0f;
		rate /= width * width;
	}
	return rate;
}

/**
 * @brief 平行光が届く割合を出す。影の中は0になる
 */
float CalculateShadowRate(float3 worldPosition, float3 normal, float3 toLight, float distanceFromCamera)
{
	// 線形のサンプラーが隣のテクセルも混ぜるため、半テクセル足す
	float filterWidth = (shadowFilter + 0.5f) * shadowMapTexelSize;

	// ライトが斜めに当たる面ほど自分の影が縞になりやすいため、大きくずらす
	float normalOffsetRate = saturate(1.0f - dot(normal, toLight));

	// 影の距離より遠い所は、読まずに影なしにする
	uint  count                             = distanceFromCamera < shadowDistance ? cascadeCount : 0;
	float rates[MAX_SHADOW_CASCADE_COUNT]   = {1.0f, 1.0f, 1.0f, 1.0f};
	float weights[MAX_SHADOW_CASCADE_COUNT] = {0.0f, 0.0f, 0.0f, 0.0f};

	// 細かい順に読み、つなぎ目の帯の中なら次のカスケードも読む
	for (uint cascadeIndex = 0; cascadeIndex < count; ++cascadeIndex)
	{
		// 法線の向きのずらしは、ライトを正面から受ける面で0になるため、ライトの向きへいつも少しずらす
		float3 offsetPosition = worldPosition + normal * (normalOffsets[cascadeIndex] * normalOffsetRate) + toLight * lightOffsets[cascadeIndex];
		float3 shadowPosition = ProjectToShadowMap(offsetPosition, lightViewProjections[cascadeIndex]);

		float weight = CalculateBlendWeight(CalculateEdgeDistance(shadowPosition), filterWidth, blendBandRatio);
		if (cascadeIndex == 0)
		{
			weight = CalculateNearWeight(weight, distanceFromCamera, nearBlendStartDistance, nearBlendEndDistance);
		}
		if (weight > 0.0f)
		{
			rates[cascadeIndex]   = SampleShadowMap(shadowPosition, cascadeIndex);
			weights[cascadeIndex] = weight;
		}
		if (weight >= 1.0f) break;
	}

	// 影の距離でいきなり消えないよう、手前から薄くする
	float fade = CalculateShadowFade(distanceFromCamera, shadowFadeStartDistance, shadowDistance);
	return lerp(1.0f, BlendCascadeRates(rates, weights), fade);
}

#endif // SHADOW_HLSLI
