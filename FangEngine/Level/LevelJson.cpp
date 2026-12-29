/**
 * @file LevelJson.cpp
 * @brief .level.jsonを読む関数の実装
 */
#include "LevelJson.h"

#include <initializer_list>

#include <nlohmann/json.hpp>

#include "Core/Math/Math.h"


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


		bool ReadVector3(const nlohmann::json& json, core::Vector3& vector3)
		{
			if (json.is_array() == false || json.size() != 3) return false;
			for (const nlohmann::json& value : json) {
				if (value.is_number() == false) return false;
			}
			vector3 = core::Vector3(json[0].get<float>(), json[1].get<float>(), json[2].get<float>());
			return true;
		}


		bool ReadObject(const nlohmann::json& json, LevelObjectData& object)
		{
			if (json.is_object() == false) return false;
			if (HasOnlyKeys(json, { "name", "transform" }) == false) return false;

			// 作る物を決める文字列
			const auto name = json.find("name");
			if (name == json.end() || name->is_string() == false) return false;
			object.name = name->get<std::string>();
			if (object.name.empty()) return false;

			// 置き方
			const auto transform = json.find("transform");
			if (transform != json.end()) {
				if (transform->is_object() == false) return false;
				if (HasOnlyKeys(*transform, { "position", "rotation", "scale" }) == false) return false;

				const auto position = transform->find("position");
				if (position != transform->end() && ReadVector3(*position, object.position) == false) return false;

				// 手で書きやすいよう、回転は軸ごとの度で書く
				const auto rotation = transform->find("rotation");
				if (rotation != transform->end()) {
					core::Vector3 degrees;
					if (ReadVector3(*rotation, degrees) == false) return false;
					object.rotation = core::Quaternion::FromEuler(core::DegreesToRadians(degrees.x), core::DegreesToRadians(degrees.y), core::DegreesToRadians(degrees.z));
				}

				const auto scale = transform->find("scale");
				if (scale != transform->end() && ReadVector3(*scale, object.scale) == false) return false;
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
		for (const nlohmann::json& object : *objects) {
			if (ReadObject(object, levelJson.objects.emplace_back()) == false) return std::nullopt;
		}
		return levelJson;
	}
} // namespace fangEngine::level
