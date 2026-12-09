/**
 * @file Main.cpp
 * @brief メイン関数の実装
 */
#include <cstdlib>
#include <memory>
#include "Application.h"
#include "Camera/FreeLookCamera.h"
#include "Character/PlayerController.h"
#include "Character/Wolf.h"
#include "CollisionLayer.h"
#include "Stage/Room.h"


int main()
{
	fangEngine::Application application;
	if (application.Initialize() == false) return EXIT_FAILURE;

	game::SetUpCollisionLayers(application.GetPhysicsWorld());

	// ゲーム中に読まないよう、アセットを起動のときに全部読む
	application.GetResourceManager().LoadAll(L"Assets");

	// 部屋と、プレイヤーの狼と、それを追うカメラを作る
	fangEngine::gameObject::GameObjectManager& gameObjectManager = application.GetGameObjectManager();
	gameObjectManager.CreateObject<game::Room>();
	const game::Wolf* playerWolf = gameObjectManager.CreateObject<game::Wolf>(
		std::make_unique<game::PlayerController>(application.GetActions(), application.GetMainView()),
		game::enCollisionLayer_Player
	);
	gameObjectManager.CreateObject<game::FreeLookCamera>(application.GetActions(), application.GetMainView(), *playerWolf);

	if (application.Run() == false) return EXIT_FAILURE;

	return 0;
}
