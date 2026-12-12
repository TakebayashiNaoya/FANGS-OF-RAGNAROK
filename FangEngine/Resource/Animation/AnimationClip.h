/**
 * @file AnimationClip.h
 * @brief .animから読んだクリップ1本
 */
#pragma once
#include <filesystem>
#include <memory>
#include "AnimationClipJson.h"
#include "Core/IResource.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	/**
	 * @brief .animから読んだクリップ1本
	 */
	class AnimationClip : public core::IResource, public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit AnimationClip(core::Memory& memory);
		~AnimationClip();

		/** @brief .animと、同じ名前の.anim.jsonを読む。読めなければ止める */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		float GetDuration() const;
		int GetTrackCount() const;
		const AnimationClipJson& GetSettings() const { return m_settings; }
		const Impl& GetImpl() const { return *m_impl; }


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;
		AnimationClipJson     m_settings;
	};
} // namespace fangEngine::resource
