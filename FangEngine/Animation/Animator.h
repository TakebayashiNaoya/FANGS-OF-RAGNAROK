/**
 * @file Animator.h
 * @brief GameObjectがアニメーションを流すための部品
 */
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Model/ModelData.h"
#include "AnimationPlayback.h"
#include "AnimationSystem.h"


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
	class Model;
} // namespace fangEngine::resource


namespace fangEngine::animation
{
	/**
	 * @brief GameObjectがアニメーションを流すための部品
	 * @details AnimationSystemのCreateAnimatorで作る。時間を進めることと姿勢を出すことは、AnimationSystemがフレームの決まった所で全員まとめて行う。
	 */
	class Animator : public core::MemoryObject, private core::Noncopyable
	{
	public:
		~Animator();

		/** @brief ステートのクリップを頭から流す */
		void Play(resource::StateId stateId);


	private:
		struct Impl;

		/** @brief モデルの骨を、骨格の関節と名前で対応させる。骨格にない骨があれば止める */
		Animator(core::Memory& memory, AnimationSystem& animationSystem, AnimatorId animatorId, const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender);

		/** @brief 再生位置を進める。Playの前は何もしない */
		void Advance(float deltaTime);

		/** @brief 今の再生位置の姿勢から骨の行列を作り、ModelRenderへ渡す。Playの前は何もしない */
		void Evaluate();


	private:
		AnimationSystem&              m_animationSystem;
		AnimatorId                    m_animatorId;
		const resource::AnimationSet& m_animationSet;
		const resource::Model&        m_model;
		render::ModelRender&          m_modelRender;

		std::array<std::uint16_t, resource::MAX_BONE_COUNT> m_jointIndices{}; // モデルの骨の番号 ➡ 骨格の関節の番号
		AnimationPlayback                                   m_playback;
		std::unique_ptr<Impl>                               m_impl;           // ozzの作業用のバッファ

		friend class AnimationSystem; // 枠を取ってから作り、毎フレーム進めるため
	};
} // namespace fangEngine::animation
