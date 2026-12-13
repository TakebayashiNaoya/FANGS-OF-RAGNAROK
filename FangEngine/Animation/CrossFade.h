/**
 * @file CrossFade.h
 * @brief Playで切り替えたクリップを重みでつなぐ
 */
#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include "AnimationPlayback.h"


namespace fangEngine::animation
{
	/** @brief 同時に混ぜる再生の数。最新と、フェードアウト中の2つ */
	constexpr size_t MAX_LAYER_COUNT = 3;


	/** @brief 再生1つと、その重み */
	struct AnimationLayer
	{
		AnimationPlayback playback;
		float             weight = 0.0f;
	};


	/**
	 * @brief フェード中の再生の並び
	 * @details 古い順に並べ、最後が最新。重みの合計はいつも1になる。
	 */
	struct CrossFade
	{
		std::array<AnimationLayer, MAX_LAYER_COUNT> layers{};
		size_t                                      count       = 0;
		float                                       fadeSeconds = 0.0f; // 最新の重みが0から1になるまでの秒
	};


	namespace detail
	{
		/** @brief 最新だけを残し、重みを1にする */
		inline void KeepNewestOnly(CrossFade& crossFade)
		{
			crossFade.layers[0] = crossFade.layers[crossFade.count - 1];
			crossFade.layers[0].weight = 1.0f;
			crossFade.count = 1;
		}


		/**
		 * @brief 古い再生の重みを、合計が「1 - 最新の重み」になるよう縮める
		 * @details 古い物どうしの重みの比は変えない。古い物の重みがすべて0なら、最新だけを残す。
		 */
		inline void NormalizeOldLayers(CrossFade& crossFade)
		{
			const size_t oldCount = crossFade.count - 1;
			float oldTotal = 0.0f;
			for (size_t layerIndex = 0; layerIndex < oldCount; ++layerIndex)
			{
				oldTotal += crossFade.layers[layerIndex].weight;
			}
			if (oldTotal <= 0.0f) {
				KeepNewestOnly(crossFade);
				return;
			}

			const float scale = (1.0f - crossFade.layers[oldCount].weight) / oldTotal;
			for (size_t layerIndex = 0; layerIndex < oldCount; ++layerIndex)
			{
				crossFade.layers[layerIndex].weight *= scale;
			}
		}
	} // namespace detail


	/**
	 * @brief 新しい再生を重み0で足す
	 * @details 並びが埋まっていれば一番古い物を捨てる。fadeSecondsが0以下か、ほかに再生がなければすぐに切り替える。
	 * startRatioは再生を始める位置、speedは再生の速さの倍率。
	 */
	inline void PushLayer(CrossFade& crossFade, const resource::AnimationSet::State& state, float fadeSeconds, float startRatio = 0.0f, float speed = 1.0f)
	{
		if (crossFade.count == MAX_LAYER_COUNT) {
			std::move(crossFade.layers.begin() + 1, crossFade.layers.end(), crossFade.layers.begin());
			--crossFade.count;
		}
		crossFade.layers[crossFade.count] = AnimationLayer{ AnimationPlayback{ &state, startRatio, speed }, 0.0f };
		++crossFade.count;
		crossFade.fadeSeconds = fadeSeconds;

		if (fadeSeconds <= 0.0f) {
			detail::KeepNewestOnly(crossFade);
			return;
		}
		detail::NormalizeOldLayers(crossFade);
	}


	/**
	 * @brief 最新の重みをdeltaTimeぶん上げ、古い物の重みを下げる
	 * @details 最新が1になったら古い物を捨てる。
	 */
	inline void AdvanceWeights(CrossFade& crossFade, float deltaTime)
	{
		if (crossFade.count <= 1) return;

		AnimationLayer& newest = crossFade.layers[crossFade.count - 1];
		newest.weight = std::min(newest.weight + deltaTime / crossFade.fadeSeconds, 1.0f);
		if (newest.weight >= 1.0f) {
			detail::KeepNewestOnly(crossFade);
			return;
		}
		detail::NormalizeOldLayers(crossFade);
	}
} // namespace fangEngine::animation
