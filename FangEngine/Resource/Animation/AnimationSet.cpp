/**
 * @file AnimationSet.cpp
 * @brief .animset.jsonから読んだ、ステートの名前とクリップの対応の実装
 */
#include "AnimationSet.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include "AnimationClip.h"
#include "Core/IResourceFinder.h"
#include "Core/Log.h"
#include "Skeleton.h"


namespace fangEngine::resource
{
	void AnimationSet::Load(const std::filesystem::path& path, const core::IResourceFinder& finder)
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
		const Skeleton& skeleton = finder.Get(folder / std::filesystem::path(animationSetJson->skeleton));
		std::vector<std::vector<const AnimationClip*>> clips;
		for (const AnimationSetJson::State& state : animationSetJson->states) {
			std::vector<const AnimationClip*>& stateClips = clips.emplace_back();
			for (const AnimationSetJson::Sample& sample : state.samples) {
				const AnimationClip& clip = finder.Get(folder / std::filesystem::path(sample.clip));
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
} // namespace fangEngine::resource
