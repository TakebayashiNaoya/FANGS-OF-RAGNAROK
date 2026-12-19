/**
 * @file LevelJson.cpp
 * @brief .level.jsonを読む関数の実装
 */
#include "LevelJson.h"
#include <set>


namespace fangEngine::level
{
	namespace
	{
		// 書き間違えたキーを黙って読み飛ばさないため、知らないキーがあれば読めなかったことにする
		bool HasOnlyKeys(const nlohmann::json& json, std::initializer_list<std::string_view> keys)
		{
			for (const auto& [key, item] : json.items()) {
				bool isKnown = false;
				for (const std::string_view known : keys) {
					if (key == known) isKnown = true;
				}
				if (isKnown == false) return false;
			}
			return true;
		}


		bool ReadPosition(const nlohmann::json& json, core::Vector3& position)
		{
			if (json.is_array() == false || json.size() != 3) return false;
			for (const nlohmann::json& value : json) {
				if (value.is_number() == false) return false;
			}
			position = core::Vector3(json[0].get<float>(), json[1].get<float>(), json[2].get<float>());
			return true;
		}


		bool ReadObject(const nlohmann::json& json, LevelJson::Object& object)
		{
			if (json.is_object() == false) return false;
			if (HasOnlyKeys(json, { "type", "name", "transform", "params" }) == false) return false;

			// 型名
			const auto type = json.find("type");
			if (type == json.end() || type->is_string() == false) return false;
			object.type = type->get<std::string>();
			if (object.type.empty()) return false;

			// 名前
			const auto name = json.find("name");
			if (name != json.end()) {
				if (name->is_string() == false) return false;
				object.name = name->get<std::string>();
			}

			// 置き方
			const auto transform = json.find("transform");
			if (transform != json.end()) {
				if (transform->is_object() == false) return false;
				if (HasOnlyKeys(*transform, { "position" }) == false) return false;
				const auto position = transform->find("position");
				if (position != transform->end() && ReadPosition(*position, object.position) == false) return false;
			}

			// 値。中身は受け取る型が読む
			const auto parameters = json.find("params");
			if (parameters != json.end()) {
				if (parameters->is_object() == false) return false;
				object.parameters = *parameters;
			}
			return true;
		}
	} // namespace


	std::optional<LevelJson> ParseLevelJson(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;
		if (HasOnlyKeys(json, { "objects" }) == false) return std::nullopt;

		const auto objects = json.find("objects");
		if (objects == json.end() || objects->is_array() == false) return std::nullopt;

		LevelJson levelJson;
		std::set<std::string, std::less<>> names;
		for (const nlohmann::json& object : *objects) {
			LevelJson::Object& added = levelJson.objects.emplace_back();
			if (ReadObject(object, added) == false) return std::nullopt;

			// 名前で引くため、同じ名前は2つ置けない
			if (added.name.empty() == false && names.insert(added.name).second == false) return std::nullopt;
		}
		return levelJson;
	}
} // namespace fangEngine::level
