/**
 * @file AnimationEvent.h
 * @brief クリップのイベントを、再生位置で判定する関数
 */
#pragma once
#include <span>
#include <string_view>
#include "Resource/Animation/AnimationClip.h"


namespace fangEngine::animation
{
	/**
	 * @brief 名前の時間窓のどれかに、クリップの位置が入っているか
	 * @details 始まりと終わりを含む。ループしないクリップが終わりで止まっている間も、終わりまでの窓は開いたままになる。
	 */
	inline bool IsWindowActiveAt(std::span<const resource::AnimationWindow> windows, std::string_view name, float ratio)
	{
		for (const resource::AnimationWindow& window : windows)
		{
			if (std::string_view(window.name) == name && window.startRatio <= ratio && ratio <= window.endRatio) return true;
		}
		return false;
	}
} // namespace fangEngine::animation
