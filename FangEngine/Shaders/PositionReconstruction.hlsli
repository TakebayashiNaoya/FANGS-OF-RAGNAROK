/**
 * @file PositionReconstruction.hlsli
 * @brief 画面のuvと深度から、ワールドの位置を戻す
 * @details C++のテストからも読むため、スウィズルを使わない。
 */
#ifndef POSITION_RECONSTRUCTION_HLSLI
#define POSITION_RECONSTRUCTION_HLSLI

float3 ReconstructWorldPosition(float2 uv, float depth, float4x4 inverseViewProjection)
{
	// uvは下に行くほど大きく、NDCのyは上に行くほど大きいため、yだけ向きを逆にする
	float4 clipPosition  = float4(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f, depth, 1.0f);
	float4 worldPosition = mul(clipPosition, inverseViewProjection);
	return float3(worldPosition.x, worldPosition.y, worldPosition.z) / worldPosition.w;
}

#endif // POSITION_RECONSTRUCTION_HLSLI
