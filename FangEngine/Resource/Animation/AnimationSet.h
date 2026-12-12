/**
 * @file AnimationSet.h
 * @brief .animset.jsonから読んだ、ステートの名前とクリップの対応
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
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
	 * @brief .animset.jsonの中身。パスは.animset.jsonのフォルダからの相対パス
	 * @details nlohmann/jsonが読む間は標準の確保を使うため、読むときだけ使うこの構造体も標準のコンテナで持つ。
	 */
	struct AnimationSetDescription
	{
		struct Sample
		{
			std::string clip;         // クリップのパス
			float       value = 0.0f; // ブレンドの軸の値。1本だけのステートでは使わない
		};
		struct State
		{
			std::string         name;
			std::vector<Sample> samples; // 軸の値の小さい順
		};

		std::string        skeleton; // 骨格のパス
		std::vector<State> states;
	};


	/** @brief .animset.jsonの中身を読む。形が違えば空を返す */
	std::optional<AnimationSetDescription> ParseAnimationSet(std::string_view text);


	/**
	 * @brief 1つのステートで流すクリップと、ブレンドの軸の値の組
	 */
	struct AnimationSample
	{
		const AnimationClip* clip  = nullptr;
		float                value = 0.0f;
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
		void Initialize(const Skeleton& skeleton, const AnimationSetDescription& description, const std::vector<std::vector<const AnimationClip*>>& clips);


	private:
		core::Memory&       m_memory;
		const Skeleton*     m_skeleton = nullptr;
		core::Vector<State> m_states;
	};
} // namespace fangEngine::resource
