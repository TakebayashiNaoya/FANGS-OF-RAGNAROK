/**
 * @file AnimationPlayback.h
 * @brief 再生中のステートと、その再生位置
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <span>
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/AnimationSet.h"


namespace fangEngine::animation
{
	/**
	 * @brief 再生中のステートと、その再生位置と速さ
	 * @details 再生位置は秒ではなく、クリップの長さに対する割合で持つ。ozzのサンプリングが割合で受け取るため。
	 */
	struct AnimationPlayback
	{
		const resource::AnimationSet::State* state     = nullptr; // Playの前はnullptr
		float                                ratio     = 0.0f;    // 0が頭、1が終わり
		float                                speed     = 1.0f;    // 再生の速さの倍率。1でクリップのまま
		bool                                 syncPhase = false;   // 足の運びをそろえる再生か。次の再生がそろえられるかを決める
	};


	/**
	 * @brief 再生位置をdeltaTimeだけ進めた割合を返す
	 * @details ループするクリップは終わりを越えたぶんだけ頭から進め、ループしないクリップは終わりで止める。
	 */
	inline float AdvanceRatio(float ratio, float deltaTime, float duration, bool loop)
	{
		const float advanced = ratio + deltaTime / duration;
		if (loop) return advanced - std::floor(advanced);
		return std::min(advanced, 1.0f);
	}


	/**
	 * @brief クリップの位置ratioでの、再生の速さの区間の倍率。どの区間にも入っていなければ1
	 * @details 始まりを含み、終わりは含まない。区間がちょうど続いているとき、つなぎ目で後ろの区間を採るため。
	 */
	inline float GetSectionSpeedAt(std::span<const resource::AnimationClipJson::SpeedSection> speedSections, float ratio)
	{
		for (const resource::AnimationClipJson::SpeedSection& speedSection : speedSections)
		{
			if (speedSection.startRatio <= ratio && ratio < speedSection.endRatio) return speedSection.speed;
		}
		return 1.0f;
	}


	/**
	 * @brief ループしないクリップを終わりまで流したか
	 * @details ループするクリップは終わらないため、いつもfalseを返す。
	 */
	inline bool IsFinishedAt(float ratio, bool loop)
	{
		return loop == false && ratio >= 1.0f;
	}
} // namespace fangEngine::animation
