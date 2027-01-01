/**
 * @file LightConstants.h
 * @brief シーンのライトをシェーダーへ渡す定数バッファ(b2)の形
 */
#pragma once
#include <cstddef>
#include <cstdint>

#include "Core/Math/Vector.h"

#include "SceneLight.h"


namespace fangEngine::render
{
	/**
	 * @brief ポイントライト1つをシェーダーへ渡す形
	 * @details HLSLの定数バッファの配列は要素が16バイトの区切りから始まるため、32バイトにそろえる。
	 */
	struct PointLightConstants
	{
		core::Vector3 position; // ワールドの位置
		float         range;    // 光が届く距離
		core::Vector3 color;    // 光の色（強さを含む）
		float         padding;
	};
	static_assert(sizeof(PointLightConstants) == 32);


	/**
	 * @brief シーンのライトをシェーダーへ渡す定数バッファ(b2)の形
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
		core::Vector3 cameraPosition;      // カメラのワールドの位置
		std::uint32_t pointLightCount;     // 使うポイントライトの数

		PointLightConstants pointLights[MAX_POINT_LIGHT_COUNT]; // ポイントライト
	};

	// HLSLのfloat3は16バイトの区切りをまたげないため、区切りの頭に置く
	static_assert(offsetof(LightConstants, direction) == 0);
	static_assert(offsetof(LightConstants, directionLightColor) == 16);
	static_assert(offsetof(LightConstants, ambientLightColor) == 32);
	static_assert(offsetof(LightConstants, cameraPosition) == 48);
	static_assert(offsetof(LightConstants, pointLightCount) == 60);
	static_assert(offsetof(LightConstants, pointLights) == 64);
} // namespace fangEngine::render
