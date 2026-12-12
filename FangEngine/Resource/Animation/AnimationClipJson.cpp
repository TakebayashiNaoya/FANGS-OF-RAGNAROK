/**
 * @file AnimationClipJson.cpp
 * @brief .anim.jsonを読む関数の実装
 */
#include "AnimationClipJson.h"
#include <nlohmann/json.hpp>
#include "AnimationClip.h"


namespace fangEngine::resource
{
	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		AnimationClipJson settings;
		const auto loop = json.find("loop");
		const auto rootMotion = json.find("rootMotion");
		if (loop == json.end() || loop->is_boolean() == false) return std::nullopt;
		if (rootMotion == json.end() || rootMotion->is_boolean() == false) return std::nullopt;
		settings.loop = loop->get<bool>();
		settings.rootMotion = rootMotion->get<bool>();

		// イベントを読む
		// timeだけなら瞬間、startとendの両方なら時間窓。混ざっていたら書き間違いとみなす
		const auto events = json.find("events");
		if (events == json.end() || events->is_array() == false) return std::nullopt;
		for (const nlohmann::json& event : *events)
		{
			if (event.is_object() == false) return std::nullopt;
			const auto name = event.find("name");
			if (name == event.end() || name->is_string() == false) return std::nullopt;
			const std::string nameText = name->get<std::string>();
			if (nameText.empty() || nameText.size() > AnimationEvent::MAX_NAME_LENGTH) return std::nullopt;

			const auto time = event.find("time");
			const auto start = event.find("start");
			const auto end = event.find("end");
			if (time != event.end()) {
				if (start != event.end() || end != event.end()) return std::nullopt;
				if (time->is_number() == false || time->get<float>() < 0.0f) return std::nullopt;
				settings.events.push_back({ nameText, time->get<float>() });
				continue;
			}
			if (start == event.end() || end == event.end()) return std::nullopt;
			if (start->is_number() == false || end->is_number() == false) return std::nullopt;
			if (start->get<float>() < 0.0f || start->get<float>() >= end->get<float>()) return std::nullopt;
			settings.windows.push_back({ nameText, start->get<float>(), end->get<float>() });
		}
		if (settings.events.size() > AnimationClip::MAX_EVENT_COUNT) return std::nullopt;
		return settings;
	}
} // namespace fangEngine::resource
