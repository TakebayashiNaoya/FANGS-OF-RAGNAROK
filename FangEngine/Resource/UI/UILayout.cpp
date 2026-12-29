/**
 * @file UILayout.cpp
 * @brief .layout.jsonから読んだ、UIの1画面ぶんの階層の実装
 */
#include "UILayout.h"

#include <cstring>
#include <fstream>
#include <iterator>

#include "Core/Log.h"

#include "Resource/Texture/Texture.h"


namespace fangEngine::resource
{
	UILayout::UILayout(core::Memory& memory)
		: m_objects(memory, core::enMemoryCategory_Asset, "UILayout")
		, m_uiParts(memory, core::enMemoryCategory_Asset, "UILayout")
	{
	}


	void UILayout::Load(const std::filesystem::path& path, const TextureBank& textureBank)
	{
		// .layout.jsonを読む
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"レイアウトのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		const std::optional<UILayoutJson> layoutJson = ParseUILayoutJson(text);
		if (layoutJson.has_value() == false) {
			core::Fatal((L"レイアウトを読めませんでした: " + path.native()).c_str());
		}

		// 画面の直下から順に1列に並べる
		for (const UILayoutJson::Object& object : layoutJson->objects) {
			AddObject(object, NO_PARENT, path.parent_path(), textureBank);
		}
	}


	void UILayout::AddObject(const UILayoutJson::Object& object, uint32_t parentIndex, const std::filesystem::path& folder, const TextureBank& textureBank)
	{
		const uint32_t index = static_cast<uint32_t>(m_objects.size());
		Object& added = m_objects.emplace_back();
		std::memcpy(added.name, object.name.data(), object.name.size());
		added.parentIndex = parentIndex;
		added.transform = object.transform;
		added.firstUIPartsIndex = static_cast<uint32_t>(m_uiParts.size());
		added.uiPartsCount = static_cast<uint32_t>(object.parts.size());

		// パーツ
		for (const UILayoutJson::Parts& source : object.parts) {
			if (const UILayoutJson::Image* image = std::get_if<UILayoutJson::Image>(&source)) {
				UILayoutImage& addedImage = m_uiParts.emplace_back().emplace<UILayoutImage>();
				addedImage.transform = image->transform;
				addedImage.color = image->color;
				if (image->texture.empty() == false) {
					const Texture& texture = textureBank.Find(folder / std::filesystem::path(image->texture));
					addedImage.texture = &texture;
				}
			}
			else if (const UILayoutJson::Gauge* gauge = std::get_if<UILayoutJson::Gauge>(&source)) {
				UILayoutGauge& addedGauge = m_uiParts.emplace_back().emplace<UILayoutGauge>();
				addedGauge.transform = gauge->transform;
				addedGauge.backgroundColor = gauge->backgroundColor;
				addedGauge.fillColor = gauge->fillColor;
			}
		}

		for (const UILayoutJson::Object& child : object.children) {
			AddObject(child, index, folder, textureBank);
		}
	}


	/************************************/


	void UILayoutBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<UILayout> layout(new (GetMemory(), core::enMemoryCategory_Asset, "UILayout") UILayout(GetMemory()));
		layout->Load(path, m_textureBank);
		Register(path, std::move(layout));
	}
} // namespace fangEngine::resource
