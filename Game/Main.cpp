/**
 * @file Main.cpp
 * @brief メイン関数の実装
 */
#include <cstdlib>
#include <memory>
#include "Application.h"
#include "Character/PlayerController.h"
#include "Character/Wolf.h"


int main()
{
	fangEngine::Application application;
	if (application.Initialize() == false) return EXIT_FAILURE;

	// プレイヤーの狼を作る
	application.GetGameObjectManager().CreateObject<game::Wolf>(
		std::make_unique<game::PlayerController>(application.GetActions(), application.GetMainView())
	);

	if (application.Run() == false) return EXIT_FAILURE;

	return 0;
}
