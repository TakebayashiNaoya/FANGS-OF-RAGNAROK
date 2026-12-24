/**
 * @file InGameScene.h
 * @brief 戦闘のシーン
 */
#pragma once
#include "Scene/IScene.h"


namespace game
{
	/**
	 * @brief 戦闘のシーン。出るときにレベルを捨てる
	 * @details 勝ち負けはBattleManagerが見張り、結果のシーンへ替える。
	 */
	class InGameScene : public fangEngine::scene::IScene
	{
	protected:
		void OnEnter() override;
		void OnExit() override;
	};
} // namespace game
