/**
 * @file ShadowConstants.h
 * @brief 影をライティングへ渡す定数バッファ(b3)の形
 */
#pragma once
#include <cstddef>
#include <cstdint>

#include "Core/Math/Matrix.h"
#include "Core/Math/Vector.h"

#include "ShadowSettings.h"


namespace fangEngine::render
{
	/**
	 * @brief 影をライティングへ渡す定数バッファ(b3)の形
	 * ライティングはこの行列で写して読むだけで、カスケードの分け方は知らない。
	 */
	struct ShadowConstants
	{
		core::Matrix	lightViewProjections[MAX_SHADOW_CASCADE_COUNT];	// ワールドの位置を、各カスケードのクリップ空間へ写す。細かい順
		core::Vector4	normalOffsets;									// カスケードごとの、法線の向きへずらす長さ（m）
		core::Vector4	lightOffsets;									// カスケードごとの、ライトの向きへずらす長さ（m）
		std::uint32_t	cascadeCount;									// 使う行列の数。0なら影を付けない。
		std::uint32_t	shadowFilter;									// PCFの読む幅
		float			shadowMapTexelSize;								// 1÷解像度
		float			blendBandRatio;									// つなぎ目の帯の幅。球の半径に対する割合
		float			shadowFadeStartDistance;						// 影を薄くし始める、カメラからの距離
		float			shadowDistance;
		float			nearBlendStartDistance;							// カメラからこの距離までは、1枚目だけを使う。
		float			nearBlendEndDistance;							// 1枚目だけの所から、帯の重みへ移し終える距離
	};
	static_assert(sizeof(ShadowConstants) == 320);
	static_assert(offsetof(ShadowConstants, normalOffsets) == 256);
	static_assert(offsetof(ShadowConstants, lightOffsets) == 272);
	static_assert(offsetof(ShadowConstants, cascadeCount) == 288);
	static_assert(offsetof(ShadowConstants, shadowFadeStartDistance) == 304);
} // namespace fangEngine::render
