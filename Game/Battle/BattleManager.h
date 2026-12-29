/**
 * @file BattleManager.h
 * @brief 戦闘の勝ち負けを見張り、決まったら結果のシーンへ替えるゲームオブジェクト
 */
#pragma once
#include <optional>
#include <vector>

#include "GameObject/IGameObject.h"
#include "GameObject/ObjectRef.h"

#include "BattleResult.h"


namespace fangEngine::scene
{
	class SceneManager;
}


namespace game
{
	class Character;


	/**
	 * @brief 戦闘の勝ち負けを見張り、決まったら結果のシーンへ替える
	 * 持ち主: GameObjectManager
	 * 持つもの: なし
	 */
	class BattleManager : public fangEngine::gameObject::IGameObject
	{
	public:
		BattleManager(fangEngine::scene::SceneManager& sceneManager, const Character& player, const std::vector<fangEngine::gameObject::ObjectRef<const Character>>& enemies);

		// このフレームに減ったHPまで見るため、ゲームの更新の後に読む
		fangEngine::gameObject::EnUpdateGroup GetUpdateGroup() const override { return fangEngine::gameObject::enUpdateGroup_Late; }

		/** @brief 勝ち負けを決める。決まっていなければ空 */
		static std::optional<BattleResult> SelectBattleResult(bool isPlayerDead, bool areAllEnemiesDead)
		{
			// 相打ちは負けにする
			if (isPlayerDead) return BattleResult::Defeat;
			if (areAllEnemiesDead) return BattleResult::Victory;
			return std::nullopt;
		}


	protected:
		void Update() override;


	private:
		/** @brief 敵が全部倒れたか */
		bool AreAllEnemiesDead() const;


	private:
		fangEngine::scene::SceneManager&                                m_sceneManager;
		fangEngine::gameObject::ObjectRef<const Character>              m_player;
		std::vector<fangEngine::gameObject::ObjectRef<const Character>> m_enemies;

		std::optional<BattleResult> m_result;
		float                       m_resultSeconds = 0.0f; // 決まってからの秒数
	};
} // namespace game
