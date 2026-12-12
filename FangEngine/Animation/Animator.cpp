/**
 * @file Animator.cpp
 * @brief GameObjectがアニメーションを流すための部品の実装
 */
#include "Animator.h"
#include <span>
#include <string>
#include <string_view>
#include "Core/Log.h"
#include "Render/Scene/ModelRender.h"
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/Skeleton.h"
#include "Resource/Model/Model.h"


namespace fangEngine::animation
{
	static_assert(MAX_LAYER_COUNT <= PoseSampler::MAX_INPUT_COUNT, "フェード中の再生をすべて混ぜられません");


	Animator::Animator(core::Memory& memory, AnimationSystem& animationSystem, AnimatorId animatorId, const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender)
		: m_animationSystem(animationSystem)
		, m_animatorId(animatorId)
		, m_animationSet(animationSet)
		, m_model(model)
		, m_modelRender(modelRender)
		, m_poseSampler(memory, animationSet.GetSkeleton())
		, m_jointMatrices(memory, core::enMemoryCategory_Animation, "Animator", animationSet.GetSkeleton().GetJointCount())
	{
		const resource::Skeleton& skeleton = animationSet.GetSkeleton();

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


	void Animator::Play(resource::StateId stateId, float fadeSeconds)
	{
		PushLayer(m_crossFade, m_animationSet.GetState(stateId), fadeSeconds);
	}


	void Animator::Advance(float deltaTime)
	{
		for (size_t layerIndex = 0; layerIndex < m_crossFade.count; ++layerIndex)
		{
			AnimationPlayback& playback = m_crossFade.layers[layerIndex].playback;
			const resource::AnimationClip& clip = *playback.state->samples[0].clip;
			playback.ratio = AdvanceRatio(playback.ratio, deltaTime, clip.GetDuration(), clip.GetSettings().loop);
		}
		AdvanceWeights(m_crossFade, deltaTime);
	}


	void Animator::Evaluate()
	{
		if (m_crossFade.count == 0) return;

		// フェード中のクリップを混ぜて、関節ごとのモデルの空間の行列を出す
		std::array<PoseInput, MAX_LAYER_COUNT> inputs;
		for (size_t layerIndex = 0; layerIndex < m_crossFade.count; ++layerIndex)
		{
			const AnimationLayer& layer = m_crossFade.layers[layerIndex];
			inputs[layerIndex] = PoseInput{ layer.playback.state->samples[0].clip, layer.playback.ratio, layer.weight };
		}
		m_poseSampler.Sample(std::span<const PoseInput>(inputs.data(), m_crossFade.count), std::span<core::Matrix>(m_jointMatrices.data(), m_jointMatrices.size()));

		// 骨の行列を作る
		// ozzの行列は右手系のため、xを裏返して左手系に直してから、逆バインド行列を先に当てる
		const core::Vector<resource::ModelBone>& bones = m_model.GetBones();
		std::array<core::Matrix, resource::MAX_BONE_COUNT> boneMatrices;
		for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
		{
			const core::Matrix jointModel = core::MirrorX(m_jointMatrices[m_jointIndices[boneIndex]]);
			boneMatrices[boneIndex] = bones[boneIndex].inverseBind * jointModel;
		}
		m_modelRender.SetBoneMatrices(std::span<const core::Matrix>(boneMatrices.data(), bones.size()));
	}
} // namespace fangEngine::animation
