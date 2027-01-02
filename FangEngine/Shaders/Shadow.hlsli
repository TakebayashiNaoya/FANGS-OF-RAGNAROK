/**
 * @file Shadow.hlsli
 * @brief シャドウマップを読み、平行光が届く割合を出す
 */
#ifndef SHADOW_HLSLI
#define SHADOW_HLSLI

#include "ShadowProjection.hlsli"

// ShadowSettings.hのMAX_SHADOW_CASCADE_COUNTと同じにする
#define MAX_SHADOW_CASCADE_COUNT 4

// ShadowConstants.hと同じ並びにする
cbuffer ShadowConstants : register(b3)
{
	row_major float4x4 lightViewProjections[MAX_SHADOW_CASCADE_COUNT];
	float4             normalOffsets; // カスケードごとの、法線の向きへずらす長さ（m）
	float4             lightOffsets;  // カスケードごとの、ライトの向きへずらす長さ（m）
	uint               cascadeCount;  // 0なら影を付けない
	uint               shadowFilter;  // PCFで読む半径（テクセル）。0なら1回だけ読む
	float              shadowMapTexelSize;
	float              blendBandRatio;
	float              shadowFadeStartDistance;
	float              shadowDistance;
	uint               isCascadeColorVisible;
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
	float rate  = 1.0f;
	uint  count = distanceFromCamera < shadowDistance ? cascadeCount : 0;

	// 細かい順に試し、写す範囲に入った最初のカスケードを読む
	for (uint cascadeIndex = 0; cascadeIndex < count; ++cascadeIndex)
	{
		// 法線の向きのずらしは、ライトを正面から受ける面で0になるため、ライトの向きへいつも少しずらす
		float3 offsetPosition = worldPosition + normal * (normalOffsets[cascadeIndex] * normalOffsetRate) + toLight * lightOffsets[cascadeIndex];
		float3 shadowPosition = ProjectToShadowMap(offsetPosition, lightViewProjections[cascadeIndex]);
		if (CalculateEdgeDistance(shadowPosition) > filterWidth)
		{
			rate = SampleShadowMap(shadowPosition, cascadeIndex);
			break;
		}
	}

	return rate;
}

#endif // SHADOW_HLSLI
