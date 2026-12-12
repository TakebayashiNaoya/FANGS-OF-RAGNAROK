/**
 * @file AnimationClip.h
 * @brief .animから読んだクリップ1本
 */
#pragma once
#include <cstddef>
#include <filesystem>
#include <memory>
#include <span>
#include "Core/IResource.h"
#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	/**
	 * @brief クリップの中で一瞬だけ起きるイベント。足音など
	 */
	struct AnimationEvent
	{
		static constexpr size_t MAX_NAME_LENGTH = 31;

		char  name[MAX_NAME_LENGTH + 1]{};
		float ratio = 0.0f; // クリップの長さに対する割合
	};


	/**
	 * @brief クリップの中で、始まりから終わりまで開いているイベント。攻撃のHitやCancelなど
	 */
	struct AnimationWindow
	{
		char  name[AnimationEvent::MAX_NAME_LENGTH + 1]{};
		float startRatio = 0.0f; // クリップの長さに対する割合
		float endRatio   = 0.0f;
	};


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

		static constexpr size_t MAX_EVENT_COUNT = 16; // 1クリップの瞬間イベントの数

		explicit AnimationClip(core::Memory& memory);
		~AnimationClip();

		/** @brief .animと、同じ名前の.anim.jsonを読む。ルートモーションのクリップは.motionも読む。読めないか、イベントがクリップの長さを越えていれば止める */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		float GetDuration() const;
		int GetTrackCount() const;
		bool IsLoop() const { return m_loop; }
		bool HasRootMotion() const { return m_rootMotion; }
		std::span<const AnimationEvent> GetEvents() const { return std::span<const AnimationEvent>(m_events.data(), m_events.size()); }
		std::span<const AnimationWindow> GetWindows() const { return std::span<const AnimationWindow>(m_windows.data(), m_windows.size()); }
		const Impl& GetImpl() const { return *m_impl; }

		/** @brief クリップの位置ratioでのRootの位置と向き。ルートモーションのないクリップでは原点を返す */
		RootTransform SampleRootTransform(float ratio) const;


	private:
		/** @brief .animと同じ名前の.motionから、Rootの位置と回転のトラックを読む。読めなければ止める */
		void LoadRootMotion(const std::filesystem::path& clipPath);


	private:
		core::Memory&                 m_memory;
		std::unique_ptr<Impl>         m_impl;
		bool                          m_loop       = false;
		bool                          m_rootMotion = false;
		core::Vector<AnimationEvent>  m_events;
		core::Vector<AnimationWindow> m_windows;
	};
} // namespace fangEngine::resource
