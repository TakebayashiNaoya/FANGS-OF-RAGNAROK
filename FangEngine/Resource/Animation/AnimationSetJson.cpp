/**
 * @file AnimationSetJson.cpp
 * @brief .animset.jsonを読む関数の実装
 */
#include "AnimationSetJson.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "AnimationResource.h"


namespace fangEngine::resource
{
	std::optional<AnimationSetJson> ParseAnimationSetJson(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		AnimationSetJson animationSetJson;
		const auto skeleton = json.find("skeleton");
		const auto states = json.find("states");
		if (skeleton == json.end() || skeleton->is_string() == false) return std::nullopt;
		if (states == json.end() || states->is_object() == false || states->empty()) return std::nullopt;
		animationSetJson.skeleton = skeleton->get<std::string>();

		// ステートごとに、クリップと軸の値の組を並べる
		// 1本だけのステートも同じ形にし、再生する側の分かれ道を減らす
		for (const auto& [name, stateJson] : states->items()) {
			if (name.size() > AnimationSet::MAX_STATE_NAME_LENGTH) return std::nullopt;
			if (stateJson.is_object() == false) return std::nullopt;
			const auto samples = stateJson.find("samples");
			if (samples == stateJson.end() || samples->is_array() == false || samples->empty()) return std::nullopt;
			const auto speed = stateJson.find("speed");
			if (speed != stateJson.end() && speed->is_number() == false) return std::nullopt;

			AnimationSetJson::State& state = animationSetJson.states.emplace_back();
			state.name = name;
			state.speed = speed == stateJson.end() ? 1.0f : speed->get<float>();
			if (state.speed <= 0.0f) return std::nullopt;
			for (const nlohmann::json& sample : *samples) {
				const auto clip = sample.find("clip");
				if (clip == sample.end() || clip->is_string() == false) return std::nullopt;
				const auto value = sample.find("value");
				if (value != sample.end() && value->is_number() == false) return std::nullopt;
				const auto phase = sample.find("phase");
				if (phase != sample.end() && phase->is_number() == false) return std::nullopt;
				const float phaseValue = phase == sample.end() ? 0.0f : phase->get<float>();
				if (phaseValue < 0.0f || phaseValue >= 1.0f) return std::nullopt;
				const auto distanceScale = sample.find("distanceScale");
				if (distanceScale != sample.end() && distanceScale->is_number() == false) return std::nullopt;
				const float distanceScaleValue = distanceScale == sample.end() ? 1.0f : distanceScale->get<float>();
				if (distanceScaleValue <= 0.0f) return std::nullopt;
				state.samples.push_back({ clip->get<std::string>(), value == sample.end() ? 0.0f : value->get<float>(), phaseValue, distanceScaleValue });
			}

			// ブレンドは両隣の値で混ぜるため、軸の値は小さい順に並べる決まりにする
			const auto byValue = [](const auto& a, const auto& b) { return a.value < b.value; };
			if (std::is_sorted(state.samples.begin(), state.samples.end(), byValue) == false) return std::nullopt;
		}
		return animationSetJson;
	}
} // namespace fangEngine::resource
