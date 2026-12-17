/**
 * @file AnimationEvent.h
 * @brief クリップのイベントを、再生位置で判定する関数
 */
#pragma once
#include <span>
#include <string_view>
#include "Resource/Animation/AnimationResource.h"


namespace fangEngine::animation
{
	/**
	 * @brief 名前の区間イベントのどれかに、クリップの位置が入っているか
	 * @details 始まりと終わりを含む。ループしないクリップが終わりで止まっている間も、終わりまで続く区間は続いたままになる。
	 */
	inline bool IsIntervalEventActiveAt(std::span<const resource::AnimationClipJson::IntervalEvent> intervalEvents, std::string_view name, float ratio)
	{
		for (const resource::AnimationClipJson::IntervalEvent& intervalEvent : intervalEvents)
		{
			if (std::string_view(intervalEvent.name) == name && intervalEvent.startRatio <= ratio && ratio <= intervalEvent.endRatio) return true;
		}
		return false;
	}
} // namespace fangEngine::animation
