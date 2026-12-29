/**
 * @file UILayoutJson.cpp
 * @brief .layout.jsonを読む関数の実装
 */
#include "UILayoutJson.h"

#include <nlohmann/json.hpp>

#include "UILayout.h"


namespace fangEngine::resource
{
	namespace
	{
		// キーがなければoutはそのまま
		bool ReadFloats(const nlohmann::json& json, const char* key, float* out, size_t count)
		{
			const auto found = json.find(key);
			if (found == json.end()) return true;
			if (found->is_array() == false || found->size() != count) return false;
			for (size_t index = 0; index < count; ++index) {
				if ((*found)[index].is_number() == false) return false;
				out[index] = (*found)[index].get<float>();
			}
			return true;
		}


		bool ReadVector2(const nlohmann::json& json, const char* key, core::Vector2& out)
		{
			float values[2] = { out.x, out.y };
			if (ReadFloats(json, key, values, 2) == false) return false;
			out = core::Vector2{ values[0], values[1] };
			return true;
		}


		bool ReadVector4(const nlohmann::json& json, const char* key, core::Vector4& out)
		{
			float values[4] = { out.x, out.y, out.z, out.w };
			if (ReadFloats(json, key, values, 4) == false) return false;
			out = core::Vector4{ values[0], values[1], values[2], values[3] };
			return true;
		}


		// 置き方のキーを読む。省いたキーはtransformのまま
		bool ReadTransform(const nlohmann::json& json, UILayoutTransform& transform)
		{
			return ReadVector2(json, "anchorMin", transform.anchorMin)
				&& ReadVector2(json, "anchorMax", transform.anchorMax)
				&& ReadVector2(json, "pivot", transform.pivot)
				&& ReadVector2(json, "position", transform.position)
				&& ReadVector2(json, "size", transform.size);
		}


		bool ReadUIParts(const nlohmann::json& json, UILayoutJson::Parts& uiParts)
		{
			if (json.is_object() == false) return false;
			const auto type = json.find("type");
			if (type == json.end() || type->is_string() == false) return false;

			// 種類ごとに要るキーを読む。知らない種類は書き間違いとして扱う
			const std::string typeName = type->get<std::string>();
			if (typeName == "Image") {
				UILayoutJson::Image& image = uiParts.emplace<UILayoutJson::Image>();
				if (ReadTransform(json, image.transform) == false) return false;
				if (ReadVector4(json, "color", image.color) == false) return false;
				const auto texture = json.find("texture");
				if (texture != json.end()) {
					if (texture->is_string() == false) return false;
					image.texture = texture->get<std::string>();
				}
				return true;
			}
			if (typeName == "Gauge") {
				// ゲージの色には決まった既定がないため、両方を書く決まりにする
				UILayoutJson::Gauge& gauge = uiParts.emplace<UILayoutJson::Gauge>();
				if (ReadTransform(json, gauge.transform) == false) return false;
				if (json.contains("backgroundColor") == false || json.contains("fillColor") == false) return false;
				return ReadVector4(json, "backgroundColor", gauge.backgroundColor)
					&& ReadVector4(json, "fillColor", gauge.fillColor);
			}
			return false;
		}


		bool ReadObject(const nlohmann::json& json, UILayoutJson::Object& object)
		{
			if (json.is_object() == false) return false;

			// 名前はFindUIObjectで引くためのもので、省いてもよい
			const auto name = json.find("name");
			if (name != json.end()) {
				if (name->is_string() == false) return false;
				object.name = name->get<std::string>();
				if (object.name.size() > UILayout::MAX_NAME_LENGTH) return false;
			}

			// 置き方
			if (ReadTransform(json, object.transform) == false) return false;

			// パーツ
			const auto parts = json.find("parts");
			if (parts != json.end()) {
				if (parts->is_array() == false) return false;
				for (const nlohmann::json& uiParts : *parts) {
					if (ReadUIParts(uiParts, object.parts.emplace_back()) == false) return false;
				}
			}

			// 子
			const auto children = json.find("children");
			if (children != json.end()) {
				if (children->is_array() == false) return false;
				for (const nlohmann::json& child : *children) {
					if (ReadObject(child, object.children.emplace_back()) == false) return false;
				}
			}
			return true;
		}
	} // namespace


	std::optional<UILayoutJson> ParseUILayoutJson(std::string_view text)
	{
		// 書き間違いを例外で受けると止め方がばらばらになるため、例外を出さずに読み、空を返す
		const nlohmann::json json = nlohmann::json::parse(text, nullptr, false);
		if (json.is_discarded() || json.is_object() == false) return std::nullopt;

		const auto objects = json.find("objects");
		if (objects == json.end() || objects->is_array() == false) return std::nullopt;

		UILayoutJson layoutJson;
		for (const nlohmann::json& object : *objects) {
			if (ReadObject(object, layoutJson.objects.emplace_back()) == false) return std::nullopt;
		}
		return layoutJson;
	}
} // namespace fangEngine::resource
