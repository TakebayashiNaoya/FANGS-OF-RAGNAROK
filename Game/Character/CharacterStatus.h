/**
 * @file CharacterStatus.h
 * @brief .character.jsonと同じ形のキャラクターの値と、それを持つバンクとステータス
 */
#pragma once
#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "Resource/ResourceBank.h"

#include "Json/JsonFile.h"


namespace game
{
	/**
	 * @brief .character.jsonと同じ形の、キャラクターの値の組
	 */
	struct CharacterParameter
	{
		std::string	modelFilePath;			// 作業フォルダから見たパス
		std::string	animationSetFilePath;	// 作業フォルダから見たパス
		std::string	hitSoundFilePath;		// 作業フォルダから見たパス
		int			maxHp       = 0;
		int			hp          = 0;
		int			attackPower = 0;
	};

	// jsonのキーとメンバの名前をそろえ、値を足したら名前もここに足す
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParameter, modelFilePath, animationSetFilePath, hitSoundFilePath, maxHp, hp, attackPower)




	/*************************************************************/


	/**
	 * @brief .character.jsonを読んで持つバンク
	 */
	class CharacterParameterBank : public fangEngine::resource::ResourceBank<CharacterParameter>
	{
	public:
		explicit CharacterParameterBank(fangEngine::core::Memory& memory) : ResourceBank(memory) {}

		const wchar_t* GetExtension() const override { return L".character.json"; }
		void Load(const std::filesystem::path& path) override { Register(path, std::make_unique<CharacterParameter>(LoadJsonFile<CharacterParameter>(path))); }
	};




	/*************************************************************/


	/**
	 * @brief jsonから読んだ元の値と、戦いで変わる今の値を持つ
	 */
	class CharacterStatus
	{
	public:
		/** @brief jsonから読んだ値を、元の値と今の値の両方に入れる */
		void Setup(const CharacterParameter& parameter)
		{
			m_master  = parameter;
			m_current = parameter;
		}

		/** @brief jsonから読んだ元の値 */
		const CharacterParameter& GetMaster() const { return m_master; }
		/** @brief ゲーム中で変わる値 */
		const CharacterParameter& GetCurrent() const { return m_current; }

		/** @brief 今のHPを減らす */
		void Damage(int damage) { m_current.hp = std::max(m_current.hp - damage, 0); }
		/** @brief 今のHPが0か */
		bool IsDead() const { return m_current.hp <= 0; }


	private:
		CharacterParameter m_master;  // jsonから読んだ元の値を保持する
		CharacterParameter m_current; // ゲーム中で変わる値を保持する
	};
} // namespace game
