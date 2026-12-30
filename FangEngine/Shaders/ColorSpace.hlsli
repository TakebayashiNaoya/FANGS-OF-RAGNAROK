/**
 * @file ColorSpace.hlsli
 * @brief 色の空間の変換
 */
#ifndef COLOR_SPACE_HLSLI
#define COLOR_SPACE_HLSLI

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

#endif // COLOR_SPACE_HLSLI
