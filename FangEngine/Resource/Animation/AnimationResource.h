/**
 * @file AnimationResource.h
 * @brief アニメーションのリソース。.skeletonの骨格、.animのクリップ、.animset.jsonのアニメーションセット
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "Resource/ResourceBank.h"
#include "AnimationSetJson.h"


namespace fangEngine::resource
{
	/**
	 * @brief .skeletonから読んだ骨格。関節の名前と親子と休みの姿勢を持つ
	 */
	class Skeleton : public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit Skeleton(core::Memory& memory);
		~Skeleton();

		/** @brief .skeletonを読む。読めなければ止める */
		void Load(const std::filesystem::path& path);

		int GetJointCount() const;
		std::string_view GetJointName(int jointIndex) const;
		const Impl& GetImpl() const { return *m_impl; }


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;
	};


	/**
	 * @brief .skeletonの骨格を持つバンク
	 */
	class SkeletonBank : public ResourceBank<Skeleton>
	{
	public:
		explicit SkeletonBank(core::Memory& memory) : ResourceBank(memory) {}

		const wchar_t* GetExtension() const override { return L".skeleton"; }
		void Load(const std::filesystem::path& path) override;
	};




	/************************************/


	constexpr size_t MAX_EVENT_NAME_LENGTH   = 31; // イベントの名前の長さ。終わりの0は含まない
	constexpr size_t MAX_INSTANT_EVENT_COUNT = 16; // 1クリップの瞬間イベントの数


	/** @brief 足音のように、一瞬だけ起きるイベント */
	struct AnimationInstantEvent
	{
		char  name[MAX_EVENT_NAME_LENGTH + 1]{};
		float ratio = 0.0f;
	};


	/** @brief Hitのように、始まりから終わりまで続くイベント */
	struct AnimationIntervalEvent
	{
		char  name[MAX_EVENT_NAME_LENGTH + 1]{};
		float startRatio = 0.0f;
		float endRatio   = 0.0f;
	};


	/** @brief 噛んだあとの硬直のように、その間だけ再生の速さを変える区間 */
	struct AnimationSpeedSection
	{
		float startRatio = 0.0f;
		float endRatio   = 0.0f;
		float speed      = 1.0f; // ステートの再生の速さに掛ける倍率
	};


	/**
	 * @brief クリップの.jsonから読んだ、クリップの再生の設定
	 * @details クリップの.jsonと同じ並びで、2か所だけ直して持つ。JSONの写しの構造体は挟まず、ここへ直接読む。
	 * 名前は、Memoryの数に入るよう固定の長さの配列にする。
	 * 時刻は、再生位置と比べられるよう秒からクリップの長さに対する割合にする。
	 */
	struct AnimationClipJson
	{
		explicit AnimationClipJson(core::Memory& memory)
			: instantEvents(memory, core::enMemoryCategory_Animation, "AnimationClip")
			, intervalEvents(memory, core::enMemoryCategory_Animation, "AnimationClip")
			, speedSections(memory, core::enMemoryCategory_Animation, "AnimationClip") {}

		bool                                 loop       = false; // 最後まで行ったら頭に戻る
		bool                                 rootMotion = false; // Rootの動きを.motionから読む
		core::Vector<AnimationInstantEvent>  instantEvents;
		core::Vector<AnimationIntervalEvent> intervalEvents;
		core::Vector<AnimationSpeedSection>  speedSections;      // 始まりの順で、重ならない
	};


	/**
	 * @brief クリップの.jsonの中身を読む
	 * @details durationはクリップの長さ(秒)で、時刻を割合に直すのに使う。memoryはイベントの配列を取る先。
	 * 形が違うか、時刻がクリップの長さを越えていれば空を返す。
	 */
	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text, float duration, core::Memory& memory);


	/**
	 * @brief クリップのある位置での、Rootの位置と向き
	 * @details ozzのまま右手系で持つ。左手系への直しは、差を出すときに行う。
	 */
	struct RootTransform
	{
		core::Vector3 position;   // メートル
		float         yaw = 0.0f; // Y軸まわりの角度。ラジアン
	};


	/**
	 * @brief .animから読んだクリップ1本
	 */
	class AnimationClip : public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit AnimationClip(core::Memory& memory);
		~AnimationClip();

		/** @brief .animと、同じ名前の.jsonを読む。ルートモーションのクリップは.motionも読む。読めないか、イベントがクリップの長さを越えていれば止める */
		void Load(const std::filesystem::path& path);

		// .animと.motionから読んだ物
		const Impl& GetImpl() const { return *m_impl; }
		float GetDuration() const;
		int GetTrackCount() const;

		/** @brief クリップの位置ratioでのRootの位置と向き。ルートモーションのないクリップでは原点を返す */
		RootTransform SampleRootTransform(float ratio) const;

		// クリップの.jsonから読んだ物
		bool IsLoop() const { return m_isLoop; }
		bool HasRootMotion() const { return m_hasRootMotion; }
		std::span<const AnimationInstantEvent> GetInstantEvents() const { return std::span<const AnimationInstantEvent>(m_instantEvents.data(), m_instantEvents.size()); }
		std::span<const AnimationIntervalEvent> GetIntervalEvents() const { return std::span<const AnimationIntervalEvent>(m_intervalEvents.data(), m_intervalEvents.size()); }
		std::span<const AnimationSpeedSection> GetSpeedSections() const { return std::span<const AnimationSpeedSection>(m_speedSections.data(), m_speedSections.size()); }


	private:
		/** @brief .animと同じ名前の.motionから、Rootの位置と回転のトラックを読む。読めなければ止める */
		void LoadRootMotion(const std::filesystem::path& clipPath);


	private:
		core::Memory&                        m_memory;
		std::unique_ptr<Impl>                m_impl;                  // ozzのクリップとルートモーションのトラック
		bool                                 m_isLoop        = false;
		bool                                 m_hasRootMotion = false;
		core::Vector<AnimationInstantEvent>  m_instantEvents;
		core::Vector<AnimationIntervalEvent> m_intervalEvents;
		core::Vector<AnimationSpeedSection>  m_speedSections;
	};


	/**
	 * @brief .animのクリップを持つバンク
	 */
	class AnimationClipBank : public ResourceBank<AnimationClip>
	{
	public:
		explicit AnimationClipBank(core::Memory& memory) : ResourceBank(memory) {}

		const wchar_t* GetExtension() const override { return L".anim"; }
		void Load(const std::filesystem::path& path) override;
	};




	/************************************/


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
	class AnimationSet : public core::MemoryObject, private core::Noncopyable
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
		void Load(const std::filesystem::path& path, const SkeletonBank& skeletonBank, const AnimationClipBank& animationClipBank);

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


	/**
	 * @brief .animset.jsonのアニメーションセットを持つバンク
	 */
	class AnimationSetBank : public ResourceBank<AnimationSet>
	{
	public:
		AnimationSetBank(core::Memory& memory, const SkeletonBank& skeletonBank, const AnimationClipBank& animationClipBank)
			: ResourceBank(memory), m_skeletonBank(skeletonBank), m_animationClipBank(animationClipBank) {}

		const wchar_t* GetExtension() const override { return L".animset.json"; }
		void Load(const std::filesystem::path& path) override;


	private:
		const SkeletonBank&      m_skeletonBank;
		const AnimationClipBank& m_animationClipBank;
	};
} // namespace fangEngine::resource
