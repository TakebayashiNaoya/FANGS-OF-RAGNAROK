/**
 * @file Animator.cpp
 * @brief GameObjectがアニメーションを流すための部品の実装
 */
#include "Animator.h"
#include <ozz/animation/runtime/local_to_model_job.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/containers/vector.h>
#include <ozz/base/maths/soa_transform.h>
#include <cassert>
#include <span>
#include <string>
#include <string_view>
#include "Core/Log.h"
#include "Core/Math/Matrix.h"
#include "Render/Scene/ModelRender.h"
#include "Resource/Animation/OzzResource.h"
#include "Resource/Model/Model.h"
#include "Ozz/OzzMath.h"


namespace fangEngine::animation
{
	/**
	 * @brief ozzがサンプリングと親子の掛け算に使う作業用のバッファ
	 * @details 中のバッファはozzの確保を通るため、アニメの種類に入る。
	 */
	struct Animator::Impl : public core::MemoryObject
	{
		ozz::animation::SamplingJob::Context context;
		ozz::vector<ozz::math::SoaTransform> locals; // 親から見た姿勢。関節4本ずつ
		ozz::vector<ozz::math::Float4x4>     models; // モデルの空間の行列。関節1本ずつ
	};


	Animator::Animator(core::Memory& memory, AnimationSystem& animationSystem, AnimatorId animatorId, const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender)
		: m_animationSystem(animationSystem)
		, m_animatorId(animatorId)
		, m_animationSet(animationSet)
		, m_model(model)
		, m_modelRender(modelRender)
	{
		const resource::Skeleton& skeleton = animationSet.GetSkeleton();
		const ozz::animation::Skeleton& ozzSkeleton = skeleton.GetImpl().skeleton;

		// 作業用のバッファを関節の数だけ取る
		// Contextは動かせない型のため、Implを作ってから大きさを決める
		m_impl.reset(new (memory, core::enMemoryCategory_Animation, "Animator") Impl());
		m_impl->context.Resize(ozzSkeleton.num_joints());
		m_impl->locals.resize(ozzSkeleton.num_soa_joints());
		m_impl->models.resize(ozzSkeleton.num_joints());

		// モデルの骨と骨格の関節は並びが違うため、名前で対応させる
		const core::Vector<resource::ModelBone>& bones = model.GetBones();
		for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
		{
			const std::string_view boneName = bones[boneIndex].name;
			int jointIndex = 0;
			while (jointIndex < skeleton.GetJointCount() && skeleton.GetJointName(jointIndex) != boneName) ++jointIndex;
			if (jointIndex == skeleton.GetJointCount()) {
				core::Fatal((L"骨格にモデルの骨がありません: " + std::wstring(boneName.begin(), boneName.end())).c_str());
			}
			m_jointIndices[boneIndex] = static_cast<std::uint16_t>(jointIndex);
		}
	}


	Animator::~Animator()
	{
		m_animationSystem.RemoveAnimator(m_animatorId);
	}


	void Animator::Play(resource::StateId stateId)
	{
		m_playback = AnimationPlayback{ &m_animationSet.GetState(stateId), 0.0f };
	}


	void Animator::Advance(float deltaTime)
	{
		if (m_playback.state == nullptr) return;

		const resource::AnimationClip& clip = *m_playback.state->samples[0].clip;
		m_playback.ratio = AdvanceRatio(m_playback.ratio, deltaTime, clip.GetDuration(), clip.GetSettings().loop);
	}


	void Animator::Evaluate()
	{
		if (m_playback.state == nullptr) return;

		// 今の再生位置で、関節ごとの親から見た姿勢を取り出す
		ozz::animation::SamplingJob sampling;
		sampling.animation = &m_playback.state->samples[0].clip->GetImpl().animation;
		sampling.context = &m_impl->context;
		sampling.ratio = m_playback.ratio;
		sampling.output = ozz::make_span(m_impl->locals);
		[[maybe_unused]] const bool sampled = sampling.Run();
		assert(sampled);

		// 親から順に掛けて、モデルの空間の行列にする
		ozz::animation::LocalToModelJob localToModel;
		localToModel.skeleton = &m_animationSet.GetSkeleton().GetImpl().skeleton;
		localToModel.input = ozz::make_span(m_impl->locals);
		localToModel.output = ozz::make_span(m_impl->models);
		[[maybe_unused]] const bool converted = localToModel.Run();
		assert(converted);

		// 骨の行列を作る
		// ozzの行列は右手系のため、xを裏返して左手系に直してから、逆バインド行列を先に当てる
		const core::Vector<resource::ModelBone>& bones = m_model.GetBones();
		std::array<core::Matrix, resource::MAX_BONE_COUNT> boneMatrices;
		for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
		{
			const core::Matrix jointModel = core::MirrorX(ToMatrix(m_impl->models[m_jointIndices[boneIndex]]));
			boneMatrices[boneIndex] = bones[boneIndex].inverseBind * jointModel;
		}
		m_modelRender.SetBoneMatrices(std::span<const core::Matrix>(boneMatrices.data(), bones.size()));
	}
} // namespace fangEngine::animation
