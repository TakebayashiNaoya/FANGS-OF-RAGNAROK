/**
 * @file AnimationSet.h
 * @brief .animset.jsonから読んだ、ステートの名前とクリップの対応
 */
#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include "AnimationSetJson.h"
#include "Core/IResource.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	class AnimationClip;
	class Skeleton;


	// ステートの一覧の何番目か
	using StateId = std::uint32_t;


	/**
	 * @brief 1つのステートで流すクリップと、ブレンドの軸の値の組
	 */
	struct AnimationSample
	{
		const AnimationClip* clip          = nullptr;
		float                value         = 0.0f;
		float                phase         = 0.0f; // 足の運びをそろえる基準の再生位置
		float                distanceScale = 1.0f; // ルートモーションの移動に掛ける倍率
	};


	/**
	 * @brief ステートの名前とクリップの対応。ゲームはステートの名前でPlayを頼む
	 */
	class AnimationSet : public core::IResource, public core::MemoryObject, private core::Noncopyable
	{
	public:
		static constexpr size_t MAX_STATE_NAME_LENGTH = 31;

		struct State
		{
			char                          name[MAX_STATE_NAME_LENGTH + 1]{};
			core::Vector<AnimationSample> samples;
			float                         speed = 1.0f; // 再生の速さの倍率
		};

		explicit AnimationSet(core::Memory& memory)
			: m_memory(memory), m_states(memory, core::enMemoryCategory_Animation, "AnimationSet") {}

		/** @brief .animset.jsonを読み、骨格とクリップを先に読んだ物から引く */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		/** @brief 名前のステートを返す。なければ止める */
		StateId GetStateId(std::string_view name) const;

		const Skeleton& GetSkeleton() const { return *m_skeleton; }
		const State& GetState(StateId stateId) const { return m_states[stateId]; }


	private:
		/** @brief 骨格とステートを持つ。クリップの関節の数が骨格と違えば止める */
		void Initialize(const Skeleton& skeleton, const AnimationSetJson& animationSetJson, const std::vector<std::vector<const AnimationClip*>>& clips);


	private:
		core::Memory&       m_memory;
		const Skeleton*     m_skeleton = nullptr;
		core::Vector<State> m_states;
	};
} // namespace fangEngine::resource
