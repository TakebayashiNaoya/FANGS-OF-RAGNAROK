/**
 * @file AnimationClip.cpp
 * @brief .animから読んだクリップ1本の実装
 */
#include "AnimationClip.h"
#include <fstream>
#include <iterator>
#include <string>
#include <nlohmann/json.hpp>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include "Core/Log.h"
#include "OzzResource.h"


namespace fangEngine::resource
{
	std::optional<ClipSettings> ParseClipSettings(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		ClipSettings settings;
		const auto loop = json.find("loop");
		const auto rootMotion = json.find("rootMotion");
		if (loop == json.end() || loop->is_boolean() == false) return std::nullopt;
		if (rootMotion == json.end() || rootMotion->is_boolean() == false) return std::nullopt;
		settings.loop = loop->get<bool>();
		settings.rootMotion = rootMotion->get<bool>();
		return settings;
	}


	// unique_ptr<Impl>を作ったり壊したりするにはImplの定義が要るため、ここに書く
	AnimationClip::AnimationClip(core::Memory& memory) : m_memory(memory) {}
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
		const std::optional<ClipSettings> settings = ParseClipSettings(text);
		if (settings.has_value() == false) {
			core::Fatal((L"クリップの設定を読めませんでした: " + settingsPath.native()).c_str());
		}
		m_settings = *settings;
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
