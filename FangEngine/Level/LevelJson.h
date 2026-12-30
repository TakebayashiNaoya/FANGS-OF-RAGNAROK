/**
 * @file LevelJson.h
 * @brief .level.jsonを読む関数
 */
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Core/Math/Vector.h"
#include "Core/Math/Quaternion.h"


namespace fangEngine::level
{
	/**
	 * @brief .level.jsonの1体ぶんのデータ。名前は前作から借りる
	 */
	struct LevelObjectData
	{
		std::string      name;
		core::Vector3    position = core::Vector3::ZERO;
		core::Quaternion rotation = core::Quaternion::IDENTITY;
		core::Vector3    scale    = core::Vector3::ONE;
	};


	/**
	 * @brief .level.jsonを読んだ中身
	 */
	struct LevelJson
	{
		std::vector<LevelObjectData> objects; // 作る順。Startもこの順
	};


	/** @brief .level.jsonの文字列を読む。壊れている・nameがない・知らないキー、なら空を返す */
	std::optional<LevelJson> ParseLevelJson(std::string_view text);
} // namespace fangEngine::level
