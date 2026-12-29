/**
 * @file ResultScene.cpp
 * @brief 戦闘の結果のシーンの実装
 */
#include "ResultScene.h"

#include "Core/Log.h"

#include "Input/Action/ActionSet.h"

#include "Scene/SceneManager.h"

#include "TitleScene.h"


namespace game
{
	using namespace fangEngine;


	void ResultScene::OnEnter()
	{
		// 結果の画面は③で足すため、それまでは出力で見る
		core::LogInfo(m_result == BattleResult::Victory ? L"戦闘の結果: 勝利" : L"戦闘の結果: 敗北");
	}


	void ResultScene::OnUpdate()
	{
		if (GetActions().Get(input::Action::Submit).IsPressed()) {
			GetSceneManager().RequestChange<TitleScene>();
		}
	}
} // namespace game
