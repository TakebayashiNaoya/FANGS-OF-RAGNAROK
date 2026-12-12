/**
 * @file AnimationClip.cpp
 * @brief .animから読んだクリップ1本の実装
 */
#include "AnimationClip.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include <ozz/animation/runtime/track_sampling_job.h>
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

		// ループの継ぎ目では、Rootが始めの位置へ飛ぶ。その差を扱わないため、ループするクリップのルートモーションは止める
		if (m_loop && m_rootMotion) {
			core::Fatal((L"ループするクリップのルートモーションは扱えません: " + settingsPath.native()).c_str());
		}
		if (m_rootMotion) LoadRootMotion(path);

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


	void AnimationClip::LoadRootMotion(const std::filesystem::path& clipPath)
	{
		// gltf2ozzは、位置と回転のトラックを1つのファイルにこの順で書く
		std::filesystem::path motionPath = clipPath;
		motionPath.replace_extension(L".motion");
		ozz::io::File file(motionPath.string().c_str(), "rb");
		if (file.opened() == false) {
			core::Fatal((L"ルートモーションのファイルを開けませんでした: " + motionPath.native()).c_str());
		}
		ozz::io::IArchive archive(&file);
		if (archive.TestTag<ozz::animation::Float3Track>() == false) {
			core::Fatal((L"ルートモーションの位置のトラックがありません: " + motionPath.native()).c_str());
		}
		archive >> m_impl->rootPositionTrack;
		if (archive.TestTag<ozz::animation::QuaternionTrack>() == false) {
			core::Fatal((L"ルートモーションの回転のトラックがありません: " + motionPath.native()).c_str());
		}
		archive >> m_impl->rootRotationTrack;

		// 版の違うファイルは空のトラックになるため、キーの数で確かめる
		// 回転はRootが回らないクリップでキーが0個になるため、位置だけを見る
		if (m_impl->rootPositionTrack.ratios().empty()) {
			core::Fatal((L"ルートモーションの位置のトラックにキーがありません: " + motionPath.native()).c_str());
		}
	}


	RootTransform AnimationClip::SampleRootTransform(float ratio) const
	{
		if (m_rootMotion == false) return RootTransform{};

		ozz::math::Float3 position;
		ozz::animation::Float3TrackSamplingJob positionJob;
		positionJob.track = &m_impl->rootPositionTrack;
		positionJob.ratio = ratio;
		positionJob.result = &position;
		positionJob.Run();

		ozz::math::Quaternion rotation;
		ozz::animation::QuaternionTrackSamplingJob rotationJob;
		rotationJob.track = &m_impl->rootRotationTrack;
		rotationJob.ratio = ratio;
		rotationJob.result = &rotation;
		rotationJob.Run();

		// gltf2ozzはY軸まわりの回転だけを書くため、四元数のyとwから角度に戻せる
		return RootTransform{ core::Vector3{ position.x, position.y, position.z }, 2.0f * std::atan2(rotation.y, rotation.w) };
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
