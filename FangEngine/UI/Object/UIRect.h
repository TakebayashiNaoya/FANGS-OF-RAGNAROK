/**
 * @file UIRect.h
 * @brief 画面に描くUIの四角
 */
#pragma once
#include "Core/Math/Vector.h"


namespace fangEngine::ui
{
	/**
	 * @brief UIの四角。バックバッファのピクセルで持つ。原点は左上。
	 */
	struct UIRect
	{
		core::Vector2 min; // 左上の角
		core::Vector2 max; // 右下の角

		/** @brief 幅と高さ */
		constexpr core::Vector2 GetSize() const { return max - min; }

		/**
		 * @brief 四角の中の点
		 * @param ratio 左上を(0, 0)、右下を(1, 1)とした割合
		 */
		constexpr core::Vector2 GetPoint(const core::Vector2& ratio) const
		{
			return core::Vector2{ min.x + (max.x - min.x) * ratio.x, min.y + (max.y - min.y) * ratio.y };
		}
	};
} // namespace fangEngine::ui
