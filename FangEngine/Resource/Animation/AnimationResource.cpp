/**
 * @file AnimationResource.cpp
 * @brief 骨格、クリップ、アニメーションセットの実装
 */
#include "AnimationResource.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include <ozz/animation/runtime/track_sampling_job.h>

#include "Core/Log.h"

#include "OzzResource.h"


namespace fangEngine::resource
{
	// unique_ptr<Impl>を作ったり壊したりするにはImplの定義が要るため、ここに書く
	Skeleton::Skeleton(core::Memory& memory) : m_memory(memory) {}
	Skeleton::~Skeleton() = default;


	void Skeleton::Load(const std::filesystem::path& path)
	{
		ozz::io::File file(path.string().c_str(), "rb");
		if (file.opened() == false) {
			core::Fatal((L"骨格のファイルを開けませんでした: " + path.native()).c_str());
		}

		// ozzは版の違うファイルを読むと、止まらずに空の骨格を返すため、関節の数で確かめる
		m_impl.reset(new (m_memory, core::enMemoryCategory_Animation, "Skeleton") Impl());
		ozz::io::IArchive archive(&file);
		if (archive.TestTag<ozz::animation::Skeleton>() == false) {
			core::Fatal((L"骨格の形式ではありません: " + path.native()).c_str());
		}
		archive >> m_impl->skeleton;
		if (m_impl->skeleton.num_joints() == 0) {
			core::Fatal((L"骨格に関節がありません: " + path.native()).c_str());
		}
	}


	int Skeleton::GetJointCount() const
	{
		return m_impl->skeleton.num_joints();
	}


	std::string_view Skeleton::GetJointName(int jointIndex) const
	{
		return m_impl->skeleton.joint_names()[jointIndex];
	}


	void SkeletonBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<Skeleton> skeleton(new (GetMemory(), core::enMemoryCategory_Animation, "Skeleton") Skeleton(GetMemory()));
		skeleton->Load(path);
		Register(path, std::move(skeleton));
	}


	/************************************/


	namespace
	{
		// 終わりちょうどに書いた時刻は、書き出しの丸めで長さをわずかに越えることがあるため、ここまでは許す
		constexpr float TIME_TOLERANCE = 0.001f;


		/** @brief 時刻(秒)がクリップの中にあるか */
		bool IsInClip(float time, float duration)
		{
			return 0.0f <= time && time <= duration + TIME_TOLERANCE;
		}


		/** @brief 時刻(秒)を、クリップの長さに対する割合に直す。再生位置が割合のため */
		float ToRatio(float time, float duration)
		{
			return std::min(time / duration, 1.0f);
		}


		/** @brief イベントのnameを、固定の長さの配列に写す。ないか、空か、長すぎればfalse */
		bool ReadName(const nlohmann::json& event, char (&name)[MAX_EVENT_NAME_LENGTH + 1])
		{
			const auto found = event.find("name");
			if (found == event.end() || found->is_string() == false) return false;
			const std::string text = found->get<std::string>();
			if (text.empty() || text.size() > MAX_EVENT_NAME_LENGTH) return false;
			std::memcpy(name, text.data(), text.size());
			return true;
		}


		/** @brief 数のキーを読む。ないか、数でなければfalse */
		bool ReadNumber(const nlohmann::json& event, const char* key, float& value)
		{
			const auto found = event.find(key);
			if (found == event.end() || found->is_number() == false) return false;
			value = found->get<float>();
			return true;
		}


		/** @brief instantEventsを読む。足音のように一瞬だけ起きる物で、nameとtimeを持つ */
		bool ReadInstantEvents(const nlohmann::json& json, float duration, core::Vector<AnimationInstantEvent>& instantEvents)
		{
			const auto events = json.find("instantEvents");
			if (events == json.end() || events->is_array() == false) return false;
			if (events->size() > MAX_INSTANT_EVENT_COUNT) return false;

			instantEvents.reserve(events->size());
			for (const nlohmann::json& event : *events)
			{
				if (event.is_object() == false) return false;
				AnimationInstantEvent& instantEvent = instantEvents.emplace_back();
				if (ReadName(event, instantEvent.name) == false) return false;

				float time = 0.0f;
				if (ReadNumber(event, "time", time) == false || IsInClip(time, duration) == false) return false;
				instantEvent.ratio = ToRatio(time, duration);
			}
			return true;
		}


		/** @brief intervalEventsを読む。Hitのように始まりから終わりまで続く物で、nameとstartとendを持つ */
		bool ReadIntervalEvents(const nlohmann::json& json, float duration, core::Vector<AnimationIntervalEvent>& intervalEvents)
		{
			const auto events = json.find("intervalEvents");
			if (events == json.end() || events->is_array() == false) return false;

			intervalEvents.reserve(events->size());
			for (const nlohmann::json& event : *events)
			{
				if (event.is_object() == false) return false;
				AnimationIntervalEvent& intervalEvent = intervalEvents.emplace_back();
				if (ReadName(event, intervalEvent.name) == false) return false;

				float start = 0.0f;
				float end = 0.0f;
				if (ReadNumber(event, "start", start) == false || ReadNumber(event, "end", end) == false) return false;
				if (IsInClip(start, duration) == false || IsInClip(end, duration) == false || start >= end) return false;
				intervalEvent.startRatio = ToRatio(start, duration);
				intervalEvent.endRatio = ToRatio(end, duration);
			}
			return true;
		}


		/** @brief speedSectionsを読む。startからendまで再生の速さにspeedを掛ける区間で、書かなければ区間はない */
		bool ReadSpeedSections(const nlohmann::json& json, float duration, core::Vector<AnimationSpeedSection>& speedSections)
		{
			const auto sections = json.find("speedSections");
			if (sections == json.end()) return true;
			if (sections->is_array() == false) return false;

			speedSections.reserve(sections->size());
			float previousEnd = 0.0f;
			for (const nlohmann::json& section : *sections)
			{
				if (section.is_object() == false) return false;
				float start = 0.0f;
				float end = 0.0f;
				float speed = 0.0f;
				if (ReadNumber(section, "start", start) == false || ReadNumber(section, "end", end) == false || ReadNumber(section, "speed", speed) == false) return false;
				if (IsInClip(start, duration) == false || IsInClip(end, duration) == false || start >= end) return false;
				if (speed <= 0.0f) return false;

				// ある位置の速さが1つに決まるよう、始まりの順に並べ、前の区間と重ねない
				if (start < previousEnd) return false;
				previousEnd = end;

				AnimationSpeedSection& speedSection = speedSections.emplace_back();
				speedSection.startRatio = ToRatio(start, duration);
				speedSection.endRatio = ToRatio(end, duration);
				speedSection.speed = speed;
			}
			return true;
		}
	} // namespace


	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text, float duration, core::Memory& memory)
	{
		AnimationClipJson clipJson(memory);

		// json読み込み
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		// ループ
		const auto loop = json.find("loop");
		if (loop == json.end() || loop->is_boolean() == false) return std::nullopt;
		clipJson.loop = loop->get<bool>();

		// ルートモーション
		const auto rootMotion = json.find("rootMotion");
		if (rootMotion == json.end() || rootMotion->is_boolean() == false) return std::nullopt;
		clipJson.rootMotion = rootMotion->get<bool>();

		// 瞬間イベント
		if (ReadInstantEvents(json, duration, clipJson.instantEvents) == false) return std::nullopt;

		// 区間イベント
		if (ReadIntervalEvents(json, duration, clipJson.intervalEvents) == false) return std::nullopt;

		// 再生の速さの区間
		if (ReadSpeedSections(json, duration, clipJson.speedSections) == false) return std::nullopt;

		return clipJson;
	}


	// unique_ptr<Impl>を作ったり壊したりするにはImplの定義が要るため、ここに書く
	AnimationClip::AnimationClip(core::Memory& memory)
		: m_memory(memory)
		, m_instantEvents(memory, core::enMemoryCategory_Animation, "AnimationClip")
		, m_intervalEvents(memory, core::enMemoryCategory_Animation, "AnimationClip")
		, m_speedSections(memory, core::enMemoryCategory_Animation, "AnimationClip")
	{
	}
	AnimationClip::~AnimationClip() = default;


	void AnimationClip::Load(const std::filesystem::path& path)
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

		// 対になる.jsonを読む
		// 再生の設定は手で書くため、ないか書き間違いなら止める
		std::filesystem::path settingsPath = path;
		settingsPath.replace_extension(L".json");
		std::ifstream settingsFile(settingsPath, std::ios::binary);
		if (settingsFile.is_open() == false) {
			core::Fatal((L"クリップの設定のファイルがありません: " + settingsPath.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(settingsFile)), std::istreambuf_iterator<char>());
		std::optional<AnimationClipJson> clipJson = ParseAnimationClipJson(text, GetDuration(), m_memory);
		if (clipJson.has_value() == false) {
			core::Fatal((L"クリップの設定を読めないか、イベントの時刻がクリップの長さを越えています: " + settingsPath.native()).c_str());
		}
		m_isLoop         = clipJson->loop;
		m_hasRootMotion  = clipJson->rootMotion;
		m_instantEvents  = std::move(clipJson->instantEvents);
		m_intervalEvents = std::move(clipJson->intervalEvents);
		m_speedSections  = std::move(clipJson->speedSections);

		// ループの継ぎ目では、Rootが始めの位置へ飛ぶ。その差を扱わないため、ループするクリップのルートモーションは止める
		if (m_isLoop && m_hasRootMotion) {
			core::Fatal((L"ループするクリップのルートモーションは扱えません: " + settingsPath.native()).c_str());
		}
		if (m_hasRootMotion) LoadRootMotion(path);
	}


	float AnimationClip::GetDuration() const
	{
		return m_impl->animation.duration();
	}


	int AnimationClip::GetTrackCount() const
	{
		return m_impl->animation.num_tracks();
	}


	RootTransform AnimationClip::SampleRootTransform(float ratio) const
	{
		if (m_hasRootMotion == false) return RootTransform{};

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


	void AnimationClipBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<AnimationClip> clip(new (GetMemory(), core::enMemoryCategory_Animation, "AnimationClip") AnimationClip(GetMemory()));
		clip->Load(path);
		Register(path, std::move(clip));
	}


	/************************************/


	void AnimationSet::Load(const std::filesystem::path& path, const SkeletonBank& skeletonBank, const AnimationClipBank& animationClipBank)
	{
		// .animset.jsonを読む
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"アニメーションセットのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		const std::optional<AnimationSetJson> animationSetJson = ParseAnimationSetJson(text);
		if (animationSetJson.has_value() == false) {
			core::Fatal((L"アニメーションセットを読めませんでした: " + path.native()).c_str());
		}

		// 骨格とクリップを、先に読んだ物から引く。パスは.animset.jsonのフォルダからの相対パス
		const std::filesystem::path folder = path.parent_path();
		const Skeleton& skeleton = skeletonBank.Find(folder / std::filesystem::path(animationSetJson->skeleton));
		std::vector<std::vector<const AnimationClip*>> clips;
		for (const AnimationSetJson::State& state : animationSetJson->states) {
			std::vector<const AnimationClip*>& stateClips = clips.emplace_back();
			for (const AnimationSetJson::Sample& sample : state.samples) {
				const AnimationClip& clip = animationClipBank.Find(folder / std::filesystem::path(sample.clip));
				stateClips.push_back(&clip);
			}
		}
		Initialize(skeleton, *animationSetJson, clips);
	}


	void AnimationSet::Initialize(const Skeleton& skeleton, const AnimationSetJson& animationSetJson, const std::vector<std::vector<const AnimationClip*>>& clips)
	{
		m_skeleton = &skeleton;
		m_states.reserve(animationSetJson.states.size());
		for (size_t stateIndex = 0; stateIndex < animationSetJson.states.size(); ++stateIndex)
		{
			const AnimationSetJson::State& source = animationSetJson.states[stateIndex];
			State& state = m_states.emplace_back(State{ {}, core::Vector<AnimationSample>(m_memory, core::enMemoryCategory_Animation, "AnimationSet") });
			std::memcpy(state.name, source.name.data(), source.name.size());
			state.speed = source.speed;

			for (size_t sampleIndex = 0; sampleIndex < source.samples.size(); ++sampleIndex)
			{
				// 骨の並びは骨格とクリップで同じ決まりのため、トラックの数が違えば別の骨格から作ったクリップになる
				const AnimationClip* clip = clips[stateIndex][sampleIndex];
				if (clip->GetTrackCount() != skeleton.GetJointCount()) {
					core::Fatal(L"クリップのトラックの数が骨格の関節の数と違います。");
				}
				state.samples.push_back({ clip, source.samples[sampleIndex].value, source.samples[sampleIndex].phase, source.samples[sampleIndex].distanceScale });
			}
		}
	}


	StateId AnimationSet::GetStateId(std::string_view name) const
	{
		for (StateId stateId = 0; stateId < m_states.size(); ++stateId) {
			if (name == m_states[stateId].name) return stateId;
		}
		core::Fatal(L"アニメーションセットにないステートです。");
	}


	void AnimationSetBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<AnimationSet> animationSet(new (GetMemory(), core::enMemoryCategory_Animation, "AnimationSet") AnimationSet(GetMemory()));
		animationSet->Load(path, m_skeletonBank, m_animationClipBank);
		Register(path, std::move(animationSet));
	}
} // namespace fangEngine::resource
