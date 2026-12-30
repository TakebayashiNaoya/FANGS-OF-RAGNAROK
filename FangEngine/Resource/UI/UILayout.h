/**
 * @file UILayout.h
 * @brief .layout.jsonから読んだ、UIの1画面ぶんの階層
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <variant>

#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "Resource/ResourceBank.h"
#include "UILayoutJson.h"


namespace fangEngine::resource
{
	class Texture;
	class TextureBank;


	/**
	 * @brief レイアウトのImageのパーツ。テクスチャはパスから引いた後の物
	 */
	struct UILayoutImage
	{
		UILayoutTransform	transform;
		core::Vector4		color = core::Vector4::ONE;	// テクスチャに掛ける色
		const Texture*		texture = nullptr;			// なければ色だけで塗る
	};


	/**
	 * @brief レイアウトのGaugeのパーツ
	 */
	struct UILayoutGauge
	{
		UILayoutTransform	transform;
		core::Vector4		backgroundColor;
		core::Vector4		fillColor;
	};


	/**
	 * @brief レイアウトのパーツ1つ
	 */
	using UILayoutParts = std::variant<UILayoutImage, UILayoutGauge>;


	/**
	 * @brief .layout.jsonから読んだ、UIの1画面ぶんの階層
	 */
	class UILayout : public core::MemoryObject, private core::Noncopyable
	{
	public:
		static constexpr size_t		MAX_NAME_LENGTH	= 31;
		static constexpr uint32_t	NO_PARENT		= UINT32_MAX;

		struct Object
		{
			char				name[MAX_NAME_LENGTH + 1]{};
			uint32_t			parentIndex = NO_PARENT;	// 画面の直下だけNO_PARENT
			UILayoutTransform	transform;
			uint32_t			firstUIPartsIndex = 0;		// パーツの並びの何番目から
			uint32_t			uiPartsCount = 0;
		};

		explicit UILayout(core::Memory& memory);

		/** @brief .layout.jsonを読み、テクスチャを先に読んだ物から引く */
		void Load(const std::filesystem::path& path, const TextureBank& textureBank);

		/** @brief 親が子より前に来る順の並び */
		const core::Vector<Object>& GetObjects() const { return m_objects; }
		const core::Vector<UILayoutParts>& GetUIParts() const { return m_uiParts; }


	private:
		/** @brief objectとその子孫を、親が先に来る順で足す */
		void AddObject(const UILayoutJson::Object& object, uint32_t parentIndex, const std::filesystem::path& folder, const TextureBank& textureBank);


	private:
		core::Vector<Object>		m_objects;
		core::Vector<UILayoutParts>	m_uiParts;
	};


	/**
	 * @brief .layout.jsonのレイアウトを持つバンク
	 */
	class UILayoutBank : public ResourceBank<UILayout>
	{
	public:
		UILayoutBank(core::Memory& memory, const TextureBank& textureBank) : ResourceBank(memory), m_textureBank(textureBank) {}

		const wchar_t* GetExtension() const override { return L".layout.json"; }
		void Load(const std::filesystem::path& path) override;


	private:
		const TextureBank& m_textureBank;
	};
} // namespace fangEngine::resource
