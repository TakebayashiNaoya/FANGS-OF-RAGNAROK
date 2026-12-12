/**
 * @file AnimationClipJson.cpp
 * @brief .anim.jsonを読む関数の実装
 */
#include "AnimationClipJson.h"
#include <nlohmann/json.hpp>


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
		return settings;
	}
} // namespace fangEngine::resource
