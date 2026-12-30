/**
 * @file Animator.h
 * @brief GameObjectがアニメーションを流すための部品
 */
#pragma once
#include <array>
#include <cstdint>
#include <string_view>

#include "Core/Math/Matrix.h"
#include "Core/Memory/FixedArray.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"

#include "Resource/Animation/AnimationResource.h"
#include "Resource/Model/ModelData.h"

#include "AnimationSystem.h"
#include "PoseSampler.h"
#include "CrossFade.h"
#include "RootMotion.h"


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
	using BoneId = std::uint16_t; // 骨格の関節の番号


	/**
	 * @brief GameObjectがアニメーションを流すための部品
	 * @details AnimationSystemのCreateAnimatorで作る。時間を進めることと姿勢を出すことは、AnimationSystemがフレームの決まった所で全員まとめて行う。
	 */
	class Animator : public core::MemoryObject, private core::Noncopyable
	{
	public:
		~Animator();

		/**
		 * @brief ステートのクリップを流す
		 * @details 前のクリップからfadeSecondsかけて重みを移す。0ならすぐに切り替える。
		 * syncPhaseなら、前の再生もsyncPhaseで始めていたときだけ、頭からではなく前の再生と同じ位置から始め、足の運びをそろえる。歩きから走りのように、足の着く割合をphaseでそろえたステートで使う。
		 */
		void Play(resource::StateId stateId, float fadeSeconds, bool syncPhase = false);

		/**
		 * @brief ブレンドの軸の値を渡す。狼の移動なら曲がりの強さ(-1が左、1が右)
		 * @details フェード中のどの再生も、自分のステートのクリップをこの値で選んで混ぜる。
		 */
		void SetBlendParameter(float value) { m_blendParameter = value; }

		/**
		 * @brief 名前の区間イベントの中に今いるか。攻撃のHitやCancelを聞く
		 * @details 最新の再生だけを見る。Playした直後から、フェードアウト中の前の攻撃の区間は終わったことになる。
		 */
		bool IsIntervalEventActive(std::string_view name) const;

		/**
		 * @brief ループしないクリップを終わりまで流したか。攻撃や回避から戻るときに聞く
		 * @details 最新の再生だけを見る。Playの前とループするクリップではfalse。
		 */
		bool IsFinished() const;

		/** @brief 最新の再生の速さの倍率。Playの前は1 */
		float GetSpeed() const;

		/**
		 * @brief 今のフレームのAdvanceで、Rootが動いたぶん
		 * @details 最新の再生だけから出し、フェードの重みは掛けない。ルートモーションのないクリップでは0。
		 */
		const RootMotion& GetRootMotion() const { return m_rootMotion; }

		/**
		 * @brief 流せるステートの一覧。名前からPlayに渡す番号を引く
		 */
		const resource::AnimationSet& GetAnimationSet() const { return m_animationSet; }

		/** @brief 骨格の関節を名前で探す。なければ止める */
		BoneId FindBone(std::string_view name) const;

		/**
		 * @brief 骨のワールド行列。攻撃の当たりを骨に付けるときに使う
		 * @details 描画と同じワールド行列を掛けるため、見た目の骨とずれない。
		 */
		core::Matrix GetBoneWorld(BoneId bone) const;


	private:
		/** @brief モデルの骨を、骨格の関節と名前で対応させる。骨格にない骨があれば止める */
		Animator(core::Memory& memory, AnimationSystem& animationSystem, AnimatorId animatorId, const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender);

		/** @brief 再生位置とフェードの重みを進め、ルートモーションを出す。Playの前は何もしない */
		void Advance(float deltaTime);

		/** @brief フェード中のクリップを混ぜた姿勢から骨の行列を作り、ModelRenderへ渡す。Playの前は何もしない */
		void Evaluate();


	private:
		AnimationSystem&              m_animationSystem;
		AnimatorId                    m_animatorId;
		const resource::AnimationSet& m_animationSet;
		const resource::Model&        m_model;
		render::ModelRender&          m_modelRender;

		std::array<std::uint16_t, resource::MAX_BONE_COUNT> m_jointIndices{}; // モデルの骨の番号 ➡ 骨格の関節の番号
		CrossFade                                           m_crossFade;
		float                                               m_blendParameter = 0.0f;
		RootMotion                                          m_rootMotion;
		PoseSampler                                         m_poseSampler;
		core::FixedArray<core::Matrix>                      m_jointMatrices;  // 関節ごとのモデルの空間の行列。左手系に直してある

		friend class AnimationSystem; // 枠を取ってから作り、毎フレーム進めるため
	};
} // namespace fangEngine::animation
