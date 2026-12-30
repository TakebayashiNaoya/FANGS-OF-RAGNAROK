/**
 * @file PoseSampler.h
 * @brief いくつかのクリップを重みで混ぜ、関節の行列を出す
 */
#pragma once
#include <cstddef>
#include <memory>
#include <span>

#include "Core/Math/Matrix.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::resource
{
	class AnimationClip;
	class Skeleton;
} // namespace fangEngine::resource


namespace fangEngine::animation
{
	/** @brief 混ぜるクリップ1本と、その再生位置と重み */
	struct PoseInput
	{
		const resource::AnimationClip* clip   = nullptr;
		float                          ratio  = 0.0f; // 0が頭、1が終わり
		float                          weight = 0.0f;
	};


	/**
	 * @brief いくつかのクリップを重みで混ぜ、関節の行列を出す
	 * @details 混ぜるのは親から見た姿勢の段で、行列にする前に行う。行列どうしを混ぜると回転が縮むため。
	 * ozzの作業用のバッファを閉じ込め、Animatorとテストにozzの型を出さない。
	 */
	class PoseSampler : private core::Noncopyable
	{
	public:
		static constexpr size_t MAX_INPUT_COUNT = 6; // フェード中の3層 × 両隣の2本

		PoseSampler(core::Memory& memory, const resource::Skeleton& skeleton);
		~PoseSampler();

		/**
		 * @brief クリップを混ぜ、関節ごとのモデルの空間の行列を書く
		 * @details 行列はozzのまま(右手系)で返す。jointMatricesは骨格の関節の数だけ要る。
		 */
		void Sample(std::span<const PoseInput> inputs, std::span<core::Matrix> jointMatrices);


	private:
		struct Impl;

		const resource::Skeleton& m_skeleton;
		std::unique_ptr<Impl>     m_impl; // ozzの作業用のバッファ
	};
} // namespace fangEngine::animation
