/**
 * @file JsonFile.cpp
 * @brief jsonのファイルを読む関数の実装
 */
#include "JsonFile.h"

#include <fstream>


namespace game
{
	using namespace fangEngine;


	nlohmann::json ReadJsonFile(const std::filesystem::path& path)
	{
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"jsonのファイルを開けませんでした: " + path.native()).c_str());
		}
		nlohmann::json json = nlohmann::json::parse(file, nullptr, false);
		if (json.is_discarded()) {
			core::Fatal((L"jsonの書き方が壊れています: " + path.native()).c_str());
		}
		return json;
	}
} // namespace game
