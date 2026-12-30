/**
 * @file Room.h
 * @brief .stage.jsonと同じ形のステージの値と、それを持つバンクと、床1枚と壁4枚の箱で作った部屋
 */
#pragma once
#include <array>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "Resource/ResourceBank.h"

#include "GameObject/IGameObject.h"

#include "Physics/Collider.h"

#include "Render/Scene/ModelRender.h"

#include "Json/JsonFile.h"


namespace game
{
	/**
	 * @brief .stage.jsonと同じ形の、ステージの値の組
	 */
	struct StageParameter
	{
		std::string	boxModelFilePath;	// 作業フォルダから見たパス
	};

	// jsonのキーとメンバの名前をそろえ、値を足したら名前もここに足す
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParameter, boxModelFilePath)




	/*************************************************************/


	/**
	 * @brief .stage.jsonを読んで持つバンク
	 */
	class StageParameterBank : public fangEngine::resource::ResourceBank<StageParameter>
	{
	public:
		explicit StageParameterBank(fangEngine::core::Memory& memory) : ResourceBank(memory) {}

		const wchar_t* GetExtension() const override { return L".stage.json"; }
		void Load(const std::filesystem::path& path) override { Register(path, std::make_unique<StageParameter>(LoadJsonFile<StageParameter>(path))); }
	};




	/*************************************************************/


	/**
	 * @brief 床1枚と壁4枚の箱で作った部屋。床の上面がy=0で、内側は原点を真ん中にした20m四方
	 */
	class Room : public fangEngine::gameObject::IGameObject
	{
	public:
		explicit Room(const std::filesystem::path& parameterFilePath) : m_parameterFilePath(parameterFilePath) {}


	protected:
		void Start() override final;


	private:
		static constexpr std::size_t BOX_COUNT = 5;


	private:
		std::filesystem::path													m_parameterFilePath;
		std::array<std::unique_ptr<fangEngine::physics::Collider>, BOX_COUNT>	m_colliders;
		std::array<std::unique_ptr<fangEngine::render::ModelRender>, BOX_COUNT>	m_modelRenders;
	};
} // namespace game
