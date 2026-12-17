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
#include "AnimationSetJson.h"
#include "Core/IResource.h"
#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	/**
	 * @brief .skeletonから読んだ骨格。関節の名前と親子と休みの姿勢を持つ
	 */
	class Skeleton : public core::IResource, public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit Skeleton(core::Memory& memory);
		~Skeleton();

		/** @brief .skeletonを読む。読めなければ止める */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		int GetJointCount() const;
		std::string_view GetJointName(int jointIndex) const;
		const Impl& GetImpl() const { return *m_impl; }


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;
	};




	/************************************/


	constexpr size_t MAX_EVENT_NAME_LENGTH   = 31; // イベントの名前の長さ。終わりの0は含まない
	constexpr size_t MAX_INSTANT_EVENT_COUNT = 16; // 1クリップの瞬間イベントの数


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

		bool loop       = false; // 最後まで行ったら頭に戻る
		bool rootMotion = false; // Rootの動きを.motionから読む

		struct InstantEvent
		{
			char  name[MAX_EVENT_NAME_LENGTH + 1]{};
			float ratio = 0.0f;
		};
		core::Vector<InstantEvent> instantEvents; // 足音のように、一瞬だけ起きる物

		struct IntervalEvent
		{
			char  name[MAX_EVENT_NAME_LENGTH + 1]{};
			float startRatio = 0.0f;
			float endRatio   = 0.0f;
		};
		core::Vector<IntervalEvent> intervalEvents; // Hitのように、始まりから終わりまで続く物

		struct SpeedSection
		{
			float startRatio = 0.0f;
			float endRatio   = 0.0f;
			float speed      = 1.0f; // ステートの再生の速さに掛ける倍率
		};
		core::Vector<SpeedSection> speedSections; // 噛んだあとの硬直のように、その間だけ再生の速さを変える区間。始まりの順で、重ならない
	};


	/**
	 * @brief クリップの.jsonの中身を読む
	 * @details durationはクリップの長さ(秒)で、時刻を割合に直すのに使う。memoryはイベントの配列を取る先。
	 * 形が違うか、時刻がクリップの長さを越えていれば空を返す。
	 */
	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text, float duration, core::Memory& memory);




	/************************************/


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
	class AnimationClip : public core::IResource, public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit AnimationClip(core::Memory& memory);
		~AnimationClip();

		/** @brief .animと、同じ名前の.jsonを読む。ルートモーションのクリップは.motionも読む。読めないか、イベントがクリップの長さを越えていれば止める */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		// .animと.motionから読んだ物
		const Impl& GetImpl() const { return *m_impl; }
		float GetDuration() const;
		int GetTrackCount() const;

		/** @brief クリップの位置ratioでのRootの位置と向き。ルートモーションのないクリップでは原点を返す */
		RootTransform SampleRootTransform(float ratio) const;

		// クリップの.jsonから読んだ物
		bool IsLoop() const { return m_json.loop; }
		bool HasRootMotion() const { return m_json.rootMotion; }
		std::span<const AnimationClipJson::InstantEvent> GetInstantEvents() const { return std::span<const AnimationClipJson::InstantEvent>(m_json.instantEvents.data(), m_json.instantEvents.size()); }
		std::span<const AnimationClipJson::IntervalEvent> GetIntervalEvents() const { return std::span<const AnimationClipJson::IntervalEvent>(m_json.intervalEvents.data(), m_json.intervalEvents.size()); }
		std::span<const AnimationClipJson::SpeedSection> GetSpeedSections() const { return std::span<const AnimationClipJson::SpeedSection>(m_json.speedSections.data(), m_json.speedSections.size()); }


	private:
		/** @brief .animと同じ名前の.motionから、Rootの位置と回転のトラックを読む。読めなければ止める */
		void LoadRootMotion(const std::filesystem::path& clipPath);


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;     // ozzのクリップとルートモーションのトラック
		AnimationClipJson     m_json;     // クリップの.jsonから読んだ物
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
