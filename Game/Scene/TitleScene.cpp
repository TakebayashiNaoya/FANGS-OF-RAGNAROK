/**
 * @file TitleScene.cpp
 * @brief タイトルのシーンの実装
 */
#include "TitleScene.h"

#include "Input/Action/ActionSet.h"

#include "Scene/SceneManager.h"

#include "LoadingScene.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr const wchar_t* BATTLE_LEVEL_FILE_PATH = L"Assets/Levels/Battle.level.json";
	}


	void TitleScene::OnUpdate()
	{
		if (GetActions().Get(input::Action::Submit).IsPressed()) {
			GetSceneManager().RequestChange<LoadingScene>(BATTLE_LEVEL_FILE_PATH);
		}
	}
} // namespace game
