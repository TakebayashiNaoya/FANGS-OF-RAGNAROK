/**
 * @file LightConstants.h
 * @brief シーンの光をシェーダーへ渡す定数バッファ(b2)の形
 */
#pragma once
#include <cstddef>
#include "Core/Math/Vector.h"


namespace fangEngine::render
{
	/**
	 * @brief シーンの光をシェーダーへ渡す定数バッファ(b2)の形
	 * @details ライティングのパスとフォワードの両方が読むため、パスの外に置く。
	 */
	struct LightConstants
	{
		core::Vector3 direction;           // 光が進む向き
		float         padding0;
		core::Vector3 directionLightColor; // ディレクションライトの色
		float         padding1;
		core::Vector3 ambientLightColor;   // アンビエントライトの色
		float         padding2;
	};

	// HLSLのfloat3は16バイトの区切りをまたげないため、区切りの頭に置く
	static_assert(offsetof(LightConstants, direction) == 0);
	static_assert(offsetof(LightConstants, directionLightColor) == 16);
	static_assert(offsetof(LightConstants, ambientLightColor) == 32);
} // namespace fangEngine::render
