/**
 * @file LevelJson.h
 * @brief .level.jsonを読む関数
 */
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <nlohmann/json.hpp>
#include "Core/Math/Vector.h"


namespace fangEngine::level
{
	/**
	 * @brief .level.jsonを読んだ中身
	 */
	struct LevelJson
	{
		struct Object
		{
			std::string    type;                                        // GameObjectRegistryに登録した型名
			std::string    name;                                        // 名前で指される物だけが持つ。なければ空
			core::Vector3  position   = core::Vector3::ZERO;            // transform.position
			nlohmann::json parameters = nlohmann::json::object();       // params。Awakeにそのまま渡す
		};
		std::vector<Object> objects; // 作る順。Startもこの順
	};


	/** @brief .level.jsonの文字列を読む。壊れている・typeがない・知らないキー・同じ名前が2つ、なら空を返す */
	std::optional<LevelJson> ParseLevelJson(std::string_view text);
} // namespace fangEngine::level
