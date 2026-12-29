/**
 * @file BlendSpace.h
 * @brief ブレンドの軸の値から、混ぜる両隣のクリップと重みを選ぶ
 */
#pragma once
#include <cmath>
#include <cstddef>
#include <span>

#include "Resource/Animation/AnimationResource.h"


namespace fangEngine::animation
{
	/** @brief 混ぜる両隣のクリップの番号と、上の重み。下の重みは1 - upperWeight */
	struct BlendSegment
	{
		size_t lowerIndex  = 0;
		size_t upperIndex  = 0;
		float  upperWeight = 0.0f;
	};


	/**
	 * @brief パラメータを挟む両隣のクリップと、その間の重みを返す
	 * @details samplesは軸の値の小さい順に並んでいる。両端の外は端の1本に張り付く。
	 */
	inline BlendSegment FindBlendSegment(std::span<const resource::AnimationSample> samples, float parameter)
	{
		const size_t lastIndex = samples.size() - 1;
		if (parameter <= samples.front().value) return BlendSegment{ 0, 0, 0.0f };
		if (parameter >= samples.back().value) return BlendSegment{ lastIndex, lastIndex, 0.0f };

		// 値がパラメータを越える最初のクリップを上にする
		// 値ちょうどのときは、そのクリップが下に来て上の重みが0になる
		size_t upperIndex = 1;
		while (samples[upperIndex].value <= parameter) ++upperIndex;
		const size_t lowerIndex = upperIndex - 1;
		const float lowerValue = samples[lowerIndex].value;
		const float upperValue = samples[upperIndex].value;
		return BlendSegment{ lowerIndex, upperIndex, (parameter - lowerValue) / (upperValue - lowerValue) };
	}


	/**
	 * @brief 混ぜている両隣のうち、重みの大きい方の番号を返す。同じなら下
	 * @details イベントはこの1本からだけ出す。両方から出すと、同じ1歩で足音が2回鳴るため。
	 */
	inline size_t GetHeavierIndex(const BlendSegment& segment)
	{
		return segment.upperWeight > 0.5f ? segment.upperIndex : segment.lowerIndex;
	}


	/**
	 * @brief ステートの再生位置を、クリップの基準の位置だけずらす
	 * @details 両隣のクリップで足の着く割合が違うため、ずらしてから混ぜる。ずらさないクリップは割合をそのまま返し、ループしないクリップの終わりの1を残す。
	 */
	inline float ShiftRatio(float ratio, float phase)
	{
		if (phase == 0.0f) return ratio;
		const float shifted = ratio + phase;
		return shifted - std::floor(shifted);
	}
} // namespace fangEngine::animation
