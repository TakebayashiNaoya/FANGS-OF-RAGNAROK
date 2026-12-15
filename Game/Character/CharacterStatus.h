/**
 * @file CharacterStatus.h
 * @brief .parameter.jsonと同じ形のキャラクターの値と、それを持つステータス
 */
#pragma once
#include <algorithm>
#include <nlohmann/json.hpp>


namespace game
{
	/**
	 * @brief .parameter.jsonと同じ形の、キャラクターの値の組
	 */
	struct CharacterParameter
	{
		int maxHp       = 0;
		int hp          = 0;
		int attackPower = 0;
	};

	// jsonのキーとメンバの名前をそろえ、値を足したら名前もここに足す
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParameter, maxHp, hp, attackPower)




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
