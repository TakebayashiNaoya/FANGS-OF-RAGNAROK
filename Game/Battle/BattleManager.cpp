/**
 * @file BattleManager.cpp
 * @brief 戦闘の勝ち負けを見張るゲームオブジェクトの実装
 */
#include "BattleManager.h"

#include <algorithm>

#include "Core/GameTime.h"

#include "Scene/SceneManager.h"

#include "Character/Character.h"
#include "Scene/ResultScene.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float RESULT_DELAY_SECONDS = 2.0f; // 決まってから結果へ替えるまで。倒れるところを見せる
	}


	BattleManager::BattleManager(scene::SceneManager& sceneManager, const Character& player, const std::vector<gameObject::ObjectRef<const Character>>& enemies)
		: m_sceneManager(sceneManager)
		, m_player(player)
		, m_enemies(enemies)
	{
	}


	void BattleManager::Update()
	{
		if (m_result.has_value() == false) {
			m_result = SelectBattleResult(m_player.Get()->IsDead(), AreAllEnemiesDead());
			return;
		}

		// 替えるのは次のフレームの先頭で、そこでこの物も消えるため、頼むのは1回だけになる
		m_resultSeconds += core::GameTime::GetInstance().GetDeltaTime();
		if (m_resultSeconds >= RESULT_DELAY_SECONDS) {
			m_sceneManager.RequestChange<ResultScene>(*m_result);
		}
	}


	bool BattleManager::AreAllEnemiesDead() const
	{
		return std::all_of(m_enemies.begin(), m_enemies.end(), [](const gameObject::ObjectRef<const Character>& enemy) { return enemy.Get()->IsDead(); });
	}
} // namespace game
