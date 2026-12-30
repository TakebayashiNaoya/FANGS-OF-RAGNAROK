/**
 * @file AnimationSystem.h
 * @brief アニメーションをまとめて動かす仕組み
 */
#pragma once
#include <cstdint>
#include <memory>

#include "Core/Memory/SlotPool.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::render
{
	class ModelRender;
} // namespace fangEngine::render


namespace fangEngine::resource
{
	class AnimationSet;
	class Model;
} // namespace fangEngine::resource


namespace fangEngine::animation
{
	// 前方宣言
	class Animator;


	// Animatorの一覧の何番目の枠か
	using AnimatorId = std::uint32_t;


	/**
	 * @brief アニメーションをまとめて動かす仕組み
	 * @details ozzの確保をmemoryに通す。骨格とクリップを読む前に作るため、ResourceManagerより先に作る。
	 */
	class AnimationSystem : private core::Noncopyable
	{
	public:
		static constexpr AnimatorId MAX_ANIMATOR_COUNT  = 64;                                                // 一度に動かせるAnimatorの数
		static constexpr AnimatorId INVALID_ANIMATOR_ID = core::IdAllocator<MAX_ANIMATOR_COUNT>::INVALID_ID; // 番号なし（64）
		using AnimatorPool = core::SlotPool<Animator*, MAX_ANIMATOR_COUNT>;                                  // 番号の枠にAnimatorの番地を入れる


	public:
		explicit AnimationSystem(core::Memory& memory);
		~AnimationSystem();

		/**
		 * @brief Animatorを作り、一覧に載せる
		 * @details Animatorが壊れると一覧から外れる。枠が足りなければnullptrを返す。
		 */
		std::unique_ptr<Animator> CreateAnimator(const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender);

		/** @brief 全員の再生位置を進める。ゲームの更新の前に呼ぶ */
		void Advance(float deltaTime);

		/** @brief 全員の姿勢から骨の行列を作る。物理の後に呼ぶ */
		void Evaluate();

		const AnimatorPool& GetAnimators() const { return m_animators; }


	private:
		/** @brief 枠を空ける */
		void RemoveAnimator(AnimatorId animatorId);


	private:
		core::Memory& m_memory;
		AnimatorPool  m_animators; // 動かすAnimatorの一覧

		friend class Animator; // 自分の枠を空けるため
	};
} // namespace fangEngine::animation
