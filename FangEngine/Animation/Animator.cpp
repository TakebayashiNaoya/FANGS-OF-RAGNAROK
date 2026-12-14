/**
 * @file Animator.cpp
 * @brief GameObjectがアニメーションを流すための部品の実装
 */
#include "Animator.h"
#include <cmath>
#include <span>
#include <string>
#include <string_view>
#include "Core/Log.h"
#include "Render/Scene/ModelRender.h"
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/Skeleton.h"
#include "Resource/Model/Model.h"
#include "AnimationEvent.h"
#include "BlendSpace.h"


namespace fangEngine::animation
{
	static_assert(MAX_LAYER_COUNT * 2 <= PoseSampler::MAX_INPUT_COUNT, "フェード中の再生ごとに両隣のクリップを混ぜられません");


	namespace
	{
		BlendSegment FindStateBlendSegment(const resource::AnimationSet::State& state, float parameter)
		{
			return FindBlendSegment(std::span<const resource::AnimationSample>(state.samples.data(), state.samples.size()), parameter);
		}
	} // namespace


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


	BoneId Animator::FindBone(std::string_view name) const
	{
		const resource::Skeleton& skeleton = m_animationSet.GetSkeleton();
		for (int jointIndex = 0; jointIndex < skeleton.GetJointCount(); ++jointIndex)
		{
			if (skeleton.GetJointName(jointIndex) == name) return static_cast<BoneId>(jointIndex);
		}
		core::Fatal((L"骨格にない骨です: " + std::wstring(name.begin(), name.end())).c_str());
	}


	core::Matrix Animator::GetBoneWorld(BoneId bone) const
	{
		return m_jointMatrices[bone] * m_modelRender.GetWorld();
	}


	void Animator::Play(resource::StateId stateId, float fadeSeconds, bool syncPhase)
	{
		PushLayer(m_crossFade, m_animationSet.GetState(stateId), fadeSeconds, syncPhase);
	}


	bool Animator::IsIntervalEventActive(std::string_view name) const
	{
		if (m_crossFade.count == 0) return false;

		// 最新の再生の、重い方のクリップで判定する
		// 区間はクリップ自身の時刻で書いてあるため、足の運びをそろえるずらしを当ててから比べる
		const AnimationPlayback& playback = m_crossFade.layers[m_crossFade.count - 1].playback;
		const BlendSegment segment = FindStateBlendSegment(*playback.state, m_blendParameter);
		const resource::AnimationSample& sample = playback.state->samples[GetHeavierIndex(segment)];
		return IsIntervalEventActiveAt(sample.clip->GetIntervalEvents(), name, ShiftRatio(playback.ratio, sample.phase));
	}


	bool Animator::IsFinished() const
	{
		if (m_crossFade.count == 0) return false;

		// ループするかは、Advanceが進め方を決めるのと同じ下のクリップで見る
		const AnimationPlayback& playback = m_crossFade.layers[m_crossFade.count - 1].playback;
		const BlendSegment segment = FindStateBlendSegment(*playback.state, m_blendParameter);
		return IsFinishedAt(playback.ratio, playback.state->samples[segment.lowerIndex].clip->IsLoop());
	}


	float Animator::GetSpeed() const
	{
		if (m_crossFade.count == 0) return 1.0f;
		return m_crossFade.layers[m_crossFade.count - 1].playback.speed;
	}


	void Animator::Advance(float deltaTime)
	{
		m_rootMotion = RootMotion{};
		for (size_t layerIndex = 0; layerIndex < m_crossFade.count; ++layerIndex)
		{
			AnimationPlayback& playback = m_crossFade.layers[layerIndex].playback;
			const BlendSegment segment = FindStateBlendSegment(*playback.state, m_blendParameter);
			const resource::AnimationClip& lowerClip = *playback.state->samples[segment.lowerIndex].clip;
			const resource::AnimationClip& upperClip = *playback.state->samples[segment.upperIndex].clip;

			// 両隣のクリップの足の運びをそろえるため、再生位置は1つの割合で持ち、長さを重みで混ぜて進める
			// クリップごとの足の着く割合の違いは、Evaluateでずらして合わせる
			// フェードの重みは倍率を掛けない秒で進めるため、倍率はここでだけ掛ける
			// クリップの.jsonで速さを変える区間は、ループと同じく下のクリップで見る
			const float duration = std::lerp(lowerClip.GetDuration(), upperClip.GetDuration(), segment.upperWeight);
			const float sectionSpeed = GetSectionSpeedAt(lowerClip.GetSpeedSections(), ShiftRatio(playback.ratio, playback.state->samples[segment.lowerIndex].phase));
			const float previousRatio = playback.ratio;
			playback.ratio = AdvanceRatio(playback.ratio, deltaTime * playback.speed * sectionSpeed, duration, lowerClip.IsLoop());

			// ルートモーションは、最新の再生の重い方のクリップから出す
			// 攻撃で進む距離がフェードの長さで変わらないよう、フェードアウト中の再生からは出さず、重みも掛けない
			if (layerIndex != m_crossFade.count - 1) continue;
			const resource::AnimationSample& sample = playback.state->samples[GetHeavierIndex(segment)];
			if (sample.clip->HasRootMotion() == false) continue;
			const resource::RootTransform previous = sample.clip->SampleRootTransform(ShiftRatio(previousRatio, sample.phase));
			const resource::RootTransform current = sample.clip->SampleRootTransform(ShiftRatio(playback.ratio, sample.phase));
			m_rootMotion = CalculateRootMotion(previous, current);

			// 同じクリップをステートごとに違う距離で使えるよう、移動にだけサンプルの倍率を掛ける。向きの変化はクリップのまま
			m_rootMotion.deltaPosition = m_rootMotion.deltaPosition * sample.distanceScale;
		}
		AdvanceWeights(m_crossFade, deltaTime);
	}


	void Animator::Evaluate()
	{
		if (m_crossFade.count == 0) return;

		// フェード中のクリップを混ぜて、関節ごとのモデルの空間の行列を出す
		// 層の重みを、両隣のクリップへ軸の重みで分ける。重みが0のクリップはサンプリングしない
		std::array<PoseInput, PoseSampler::MAX_INPUT_COUNT> inputs;
		size_t inputCount = 0;
		for (size_t layerIndex = 0; layerIndex < m_crossFade.count; ++layerIndex)
		{
			const AnimationLayer& layer = m_crossFade.layers[layerIndex];
			const resource::AnimationSet::State& state = *layer.playback.state;
			const BlendSegment segment = FindStateBlendSegment(state, m_blendParameter);
			const float lowerWeight = layer.weight * (1.0f - segment.upperWeight);
			const float upperWeight = layer.weight * segment.upperWeight;
			const resource::AnimationSample& lower = state.samples[segment.lowerIndex];
			const resource::AnimationSample& upper = state.samples[segment.upperIndex];
			if (lowerWeight > 0.0f) inputs[inputCount++] = PoseInput{ lower.clip, ShiftRatio(layer.playback.ratio, lower.phase), lowerWeight };
			if (upperWeight > 0.0f) inputs[inputCount++] = PoseInput{ upper.clip, ShiftRatio(layer.playback.ratio, upper.phase), upperWeight };
		}
		m_poseSampler.Sample(std::span<const PoseInput>(inputs.data(), inputCount), std::span<core::Matrix>(m_jointMatrices.data(), m_jointMatrices.size()));

		// ozzの行列は右手系のため、xを裏返して左手系に直す
		// 描画とGetBoneWorldの両方が使うため、ここで1回だけ直す
		for (core::Matrix& jointMatrix : m_jointMatrices) jointMatrix = core::MirrorX(jointMatrix);

		// 骨の行列を作る。逆バインド行列を先に当てる
		const core::Vector<resource::ModelBone>& bones = m_model.GetBones();
		std::array<core::Matrix, resource::MAX_BONE_COUNT> boneMatrices;
		for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
		{
			boneMatrices[boneIndex] = bones[boneIndex].inverseBind * m_jointMatrices[m_jointIndices[boneIndex]];
		}
		m_modelRender.SetBoneMatrices(std::span<const core::Matrix>(boneMatrices.data(), bones.size()));
	}
} // namespace fangEngine::animation
