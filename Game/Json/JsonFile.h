/**
 * @file JsonFile.h
 * @brief jsonのファイルを読んで構造体にする関数
 */
#pragma once
#include <filesystem>

#include <nlohmann/json.hpp>

#include "Core/Log.h"


namespace game
{
	/** @brief jsonのファイルを読む。開けないか壊れていれば止める */
	nlohmann::json ReadJsonFile(const std::filesystem::path& path);


	/** @brief jsonに、構造体のマクロに書いていないキーがあるか */
	template <typename T>
	bool HasUnknownKey(const nlohmann::json& json, const T& value)
	{
		// 構造体をjsonに戻すと、マクロに書いた名前だけがキーになる
		const nlohmann::json written = value;
		for (const auto& [key, item] : json.items()) {
			if (written.contains(key) == false) return true;
		}
		return false;
	}


	/** @brief jsonのファイルを読み、NLOHMANN_DEFINE_TYPE_*を書いた構造体にする。キーがない・型が違う・知らないキーがあれば止める */
	template <typename T>
	T LoadJsonFile(const std::filesystem::path& path)
	{
		const nlohmann::json json = ReadJsonFile(path);

		// nlohmannは書き間違いを例外で知らせるため、ここで受けて、ほかの読み込みと同じく止める
		T value{};
		try {
			value = json.get<T>();
		}
		catch (const nlohmann::json::exception&) {
			fangEngine::core::Fatal((L"jsonにキーがないか、値の型が違います: " + path.native()).c_str());
		}

		// マクロに名前を書き忘れると、jsonに書いた値が黙って読まれないため止める
		if (HasUnknownKey(json, value)) {
			fangEngine::core::Fatal((L"構造体のマクロに書いていないキーがjsonにあります: " + path.native()).c_str());
		}
		return value;
	}
} // namespace game
