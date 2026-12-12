/**
 * @file AnimationClip.h
 * @brief .animから読んだクリップ1本と、対になる.anim.jsonの設定
 */
#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>
#include "Core/IResource.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	/**
	 * @brief .anim.jsonに書く、クリップの再生の設定
	 */
	struct ClipSettings
	{
		bool loop       = false; // 最後まで行ったら頭に戻る
		bool rootMotion = false; // Rootの動きを.motionから読む
	};


	/** @brief .anim.jsonの中身を読む。形が違えば空を返す */
	std::optional<ClipSettings> ParseClipSettings(std::string_view text);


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
		const ClipSettings& GetSettings() const { return m_settings; }
		const Impl& GetImpl() const { return *m_impl; }


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;
		ClipSettings          m_settings;
	};
} // namespace fangEngine::resource
