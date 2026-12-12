/**
 * @file AnimationSet.cpp
 * @brief .animset.jsonから読んだ、ステートの名前とクリップの対応の実装
 */
#include "AnimationSet.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "AnimationClip.h"
#include "Core/IResourceFinder.h"
#include "Core/Log.h"
#include "Skeleton.h"


namespace fangEngine::resource
{
	std::optional<AnimationSetDescription> ParseAnimationSet(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		AnimationSetDescription description;
		const auto skeleton = json.find("skeleton");
		const auto states = json.find("states");
		if (skeleton == json.end() || skeleton->is_string() == false) return std::nullopt;
		if (states == json.end() || states->is_object() == false || states->empty()) return std::nullopt;
		description.skeleton = skeleton->get<std::string>();

		// ステートごとに、クリップと軸の値の組を並べる
		// 1本だけのステートも同じ形にし、再生する側の分かれ道を減らす
		for (const auto& [name, samples] : states->items()) {
			if (name.size() > AnimationSet::MAX_STATE_NAME_LENGTH) return std::nullopt;
			if (samples.is_array() == false || samples.empty()) return std::nullopt;

			AnimationSetDescription::State& state = description.states.emplace_back();
			state.name = name;
			for (const nlohmann::json& sample : samples) {
				const auto clip = sample.find("clip");
				if (clip == sample.end() || clip->is_string() == false) return std::nullopt;
				const auto value = sample.find("value");
				if (value != sample.end() && value->is_number() == false) return std::nullopt;
				state.samples.push_back({ clip->get<std::string>(), value == sample.end() ? 0.0f : value->get<float>() });
			}

			// ブレンドは両隣の値で混ぜるため、軸の値は小さい順に並べる決まりにする
			const auto byValue = [](const auto& a, const auto& b) { return a.value < b.value; };
			if (std::is_sorted(state.samples.begin(), state.samples.end(), byValue) == false) return std::nullopt;
		}
		return description;
	}


	void AnimationSet::Load(const std::filesystem::path& path, const core::IResourceFinder& finder)
	{
		// .animset.jsonを読む
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"アニメーションセットのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		const std::optional<AnimationSetDescription> description = ParseAnimationSet(text);
		if (description.has_value() == false) {
			core::Fatal((L"アニメーションセットを読めませんでした: " + path.native()).c_str());
		}

		// 骨格とクリップを、先に読んだ物から引く。パスは.animset.jsonのフォルダからの相対パス
		const std::filesystem::path folder = path.parent_path();
		const Skeleton& skeleton = finder.Get(folder / std::filesystem::path(description->skeleton));
		std::vector<std::vector<const AnimationClip*>> clips;
		for (const AnimationSetDescription::State& state : description->states) {
			std::vector<const AnimationClip*>& stateClips = clips.emplace_back();
			for (const AnimationSetDescription::Sample& sample : state.samples) {
				const AnimationClip& clip = finder.Get(folder / std::filesystem::path(sample.clip));
				stateClips.push_back(&clip);
			}
		}
		Initialize(skeleton, *description, clips);
	}


	void AnimationSet::Initialize(const Skeleton& skeleton, const AnimationSetDescription& description, const std::vector<std::vector<const AnimationClip*>>& clips)
	{
		m_skeleton = &skeleton;
		m_states.reserve(description.states.size());
		for (size_t stateIndex = 0; stateIndex < description.states.size(); ++stateIndex)
		{
			const AnimationSetDescription::State& source = description.states[stateIndex];
			State& state = m_states.emplace_back(State{ {}, core::Vector<AnimationSample>(m_memory, core::enMemoryCategory_Animation, "AnimationSet") });
			std::memcpy(state.name, source.name.data(), source.name.size());

			for (size_t sampleIndex = 0; sampleIndex < source.samples.size(); ++sampleIndex)
			{
				// 骨の並びは骨格とクリップで同じ決まりのため、トラックの数が違えば別の骨格から作ったクリップになる
				const AnimationClip* clip = clips[stateIndex][sampleIndex];
				if (clip->GetTrackCount() != skeleton.GetJointCount()) {
					core::Fatal(L"クリップのトラックの数が骨格の関節の数と違います。");
				}
				state.samples.push_back({ clip, source.samples[sampleIndex].value });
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
} // namespace fangEngine::resource
