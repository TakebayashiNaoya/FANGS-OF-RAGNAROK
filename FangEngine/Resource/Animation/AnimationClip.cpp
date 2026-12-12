/**
 * @file AnimationClip.cpp
 * @brief .animから読んだクリップ1本の実装
 */
#include "AnimationClip.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include "Core/Log.h"
#include "AnimationClipJson.h"
#include "OzzResource.h"


namespace fangEngine::resource
{
	// unique_ptr<Impl>を作ったり壊したりするにはImplの定義が要るため、ここに書く
	AnimationClip::AnimationClip(core::Memory& memory)
		: m_memory(memory)
		, m_events(memory, core::enMemoryCategory_Animation, "AnimationClip")
		, m_windows(memory, core::enMemoryCategory_Animation, "AnimationClip")
	{
	}
	AnimationClip::~AnimationClip() = default;


	void AnimationClip::Load(const std::filesystem::path& path, const core::IResourceFinder&)
	{
		// クリップを読む
		// ozzは版の違うファイルを読むと、止まらずに空のクリップを返すため、トラックの数で確かめる
		ozz::io::File file(path.string().c_str(), "rb");
		if (file.opened() == false) {
			core::Fatal((L"クリップのファイルを開けませんでした: " + path.native()).c_str());
		}
		m_impl.reset(new (m_memory, core::enMemoryCategory_Animation, "AnimationClip") Impl());
		ozz::io::IArchive archive(&file);
		if (archive.TestTag<ozz::animation::Animation>() == false) {
			core::Fatal((L"クリップの形式ではありません: " + path.native()).c_str());
		}
		archive >> m_impl->animation;
		if (m_impl->animation.num_tracks() == 0) {
			core::Fatal((L"クリップにトラックがありません: " + path.native()).c_str());
		}

		// 対になる.anim.jsonを読む
		// 再生の設定は手で書くため、ないか書き間違いなら止める
		std::filesystem::path settingsPath = path;
		settingsPath += L".json";
		std::ifstream settingsFile(settingsPath, std::ios::binary);
		if (settingsFile.is_open() == false) {
			core::Fatal((L"クリップの設定のファイルがありません: " + settingsPath.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(settingsFile)), std::istreambuf_iterator<char>());
		const std::optional<AnimationClipJson> settings = ParseAnimationClipJson(text);
		if (settings.has_value() == false) {
			core::Fatal((L"クリップの設定を読めませんでした: " + settingsPath.native()).c_str());
		}
		m_loop = settings->loop;
		m_rootMotion = settings->rootMotion;

		// イベントの秒を、クリップの長さに対する割合に直す
		// 再生位置が割合のため。終わりちょうどに書いた時刻は、書き出しの丸めで長さをわずかに越えることがあるので1に丸める
		constexpr float TIME_TOLERANCE = 0.001f;
		const float duration = GetDuration();
		const auto toRatio = [&](float time) {
			if (time > duration + TIME_TOLERANCE) {
				core::Fatal((L"イベントの時刻がクリップの長さを越えています: " + settingsPath.native()).c_str());
			}
			return std::min(time / duration, 1.0f);
		};
		m_events.reserve(settings->events.size());
		for (const AnimationClipJson::Event& source : settings->events)
		{
			AnimationEvent& event = m_events.emplace_back();
			std::memcpy(event.name, source.name.data(), source.name.size());
			event.ratio = toRatio(source.time);
		}
		m_windows.reserve(settings->windows.size());
		for (const AnimationClipJson::Window& source : settings->windows)
		{
			AnimationWindow& window = m_windows.emplace_back();
			std::memcpy(window.name, source.name.data(), source.name.size());
			window.startRatio = toRatio(source.start);
			window.endRatio = toRatio(source.end);
		}
	}


	float AnimationClip::GetDuration() const
	{
		return m_impl->animation.duration();
	}


	int AnimationClip::GetTrackCount() const
	{
		return m_impl->animation.num_tracks();
	}
} // namespace fangEngine::resource
