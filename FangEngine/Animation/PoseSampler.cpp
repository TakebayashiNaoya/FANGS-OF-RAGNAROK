/**
 * @file PoseSampler.cpp
 * @brief いくつかのクリップを重みで混ぜ、関節の行列を出す処理の実装
 */
#include "PoseSampler.h"

#include <array>
#include <cassert>

#include <ozz/base/containers/vector.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/animation/runtime/blending_job.h>
#include <ozz/animation/runtime/local_to_model_job.h>

#include "Core/Memory/MemoryObject.h"

#include "Resource/Animation/OzzResource.h"
#include "Ozz/OzzMath.h"


namespace fangEngine::animation
{
	/**
	 * @brief ozzがサンプリングと混ぜ合わせと親子の掛け算に使う作業用のバッファ
	 * @details 中のバッファはozzの確保を通るため、アニメの種類に入る。
	 */
	struct PoseSampler::Impl : public core::MemoryObject
	{
		std::array<ozz::animation::SamplingJob::Context, MAX_INPUT_COUNT>   contexts;
		std::array<ozz::vector<ozz::math::SoaTransform>, MAX_INPUT_COUNT> sampledLocals; // クリップごとの親から見た姿勢。関節4本ずつ
		ozz::vector<ozz::math::SoaTransform>                               blendedLocals; // 混ぜた後の親から見た姿勢
		ozz::vector<ozz::math::Float4x4>                                   models;        // モデルの空間の行列。関節1本ずつ
	};


	PoseSampler::PoseSampler(core::Memory& memory, const resource::Skeleton& skeleton)
		: m_skeleton(skeleton)
	{
		const ozz::animation::Skeleton& ozzSkeleton = skeleton.GetImpl().skeleton;

		// 作業用のバッファを関節の数だけ取る
		// Contextは動かせない型のため、Implを作ってから大きさを決める
		m_impl.reset(new (memory, core::enMemoryCategory_Animation, "PoseSampler") Impl());
		for (size_t inputIndex = 0; inputIndex < MAX_INPUT_COUNT; ++inputIndex)
		{
			m_impl->contexts[inputIndex].Resize(ozzSkeleton.num_joints());
			m_impl->sampledLocals[inputIndex].resize(ozzSkeleton.num_soa_joints());
		}
		m_impl->blendedLocals.resize(ozzSkeleton.num_soa_joints());
		m_impl->models.resize(ozzSkeleton.num_joints());
	}


	PoseSampler::~PoseSampler() = default;


	void PoseSampler::Sample(std::span<const PoseInput> inputs, std::span<core::Matrix> jointMatrices)
	{
		assert(inputs.empty() == false && inputs.size() <= MAX_INPUT_COUNT);
		assert(jointMatrices.size() == m_impl->models.size());

		const ozz::animation::Skeleton& ozzSkeleton = m_skeleton.GetImpl().skeleton;

		// クリップごとに、再生位置の親から見た姿勢を取り出す
		std::array<ozz::animation::BlendingJob::Layer, MAX_INPUT_COUNT> layers;
		for (size_t inputIndex = 0; inputIndex < inputs.size(); ++inputIndex)
		{
			ozz::animation::SamplingJob sampling;
			sampling.animation = &inputs[inputIndex].clip->GetImpl().animation;
			sampling.context = &m_impl->contexts[inputIndex];
			sampling.ratio = inputs[inputIndex].ratio;
			sampling.output = ozz::make_span(m_impl->sampledLocals[inputIndex]);
			[[maybe_unused]] const bool sampled = sampling.Run();
			assert(sampled);

			layers[inputIndex].weight = inputs[inputIndex].weight;
			layers[inputIndex].transform = ozz::make_span(m_impl->sampledLocals[inputIndex]);
		}

		// 重みで混ぜる
		// 重みの合計がしきい値より小さいと、足りないぶんをバインドポーズで埋める
		ozz::animation::BlendingJob blending;
		blending.layers = ozz::span<const ozz::animation::BlendingJob::Layer>(layers.data(), inputs.size());
		blending.rest_pose = ozzSkeleton.joint_rest_poses();
		blending.output = ozz::make_span(m_impl->blendedLocals);
		[[maybe_unused]] const bool blended = blending.Run();
		assert(blended);

		// 親から順に掛けて、モデルの空間の行列にする
		ozz::animation::LocalToModelJob localToModel;
		localToModel.skeleton = &ozzSkeleton;
		localToModel.input = ozz::make_span(m_impl->blendedLocals);
		localToModel.output = ozz::make_span(m_impl->models);
		[[maybe_unused]] const bool converted = localToModel.Run();
		assert(converted);

		for (size_t jointIndex = 0; jointIndex < m_impl->models.size(); ++jointIndex)
		{
			jointMatrices[jointIndex] = ToMatrix(m_impl->models[jointIndex]);
		}
	}
} // namespace fangEngine::animation
