/**
 * @file InGameScene.cpp
 * @brief 戦闘のシーンの実装
 */
#include "InGameScene.h"

#include "Level/LevelManager.h"

#include "UI/UIContext.h"

#include "UI/InGameScreen.h"


namespace game
{
	void InGameScene::OnEnter()
	{
		GetUIContext().Screens().Open<InGameScreen>();
	}


	void InGameScene::OnExit()
	{
		// 結果の後ろに戦闘を残さないため、出るときに全部捨てる
		GetLevelManager().Unload();
		GetUIContext().Screens().Close<InGameScreen>();
	}
} // namespace game
