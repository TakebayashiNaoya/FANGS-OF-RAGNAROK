/**
 * @file Main.cpp
 * @brief メイン関数の実装
 */
#include <cstdlib>
#include <memory>
#include <utility>
#include "Application.h"
#include "Audio/AudioSystem.h"
#include "Camera/FreeLookCamera.h"
#include "Character/CharacterStatus.h"
#include "Character/Enemy/EnemyController.h"
#include "Character/Player/PlayerController.h"
#include "Character/Wolf/Wolf.h"
#include "CollisionLayer.h"
#include "Stage/Room.h"
#include "UI/InGameScreen.h"
#include "UI/InGameUI.h"


int main()
{
	// アプリケーションの初期化
	fangEngine::Application application;
	application.Initialize();

	// 当たり判定のレイヤー同士で当たる組み合わせを表に書く
	game::SetUpCollisionLayers(application.GetPhysicsWorld());

	// ゲーム中に読まないよう、アセットを起動のときに全部読む
	application.GetResourceManager().AddResourceBank<game::CharacterParameterBank>();
	application.GetResourceManager().AddResourceBank<game::StageParameterBank>();
	application.GetResourceManager().LoadAll(L"Assets");
	fangEngine::audio::AudioSystem::GetInstance().LoadAll(L"Assets/Sounds");

	// 画面は起動のときに全部作り、終了まで持つ
	fangEngine::ui::UIContext& uiContext = application.GetUIContext();
	uiContext.AddUIScreen<game::InGameScreen>(L"Assets/UI/InGame.layout.json");
	uiContext.Screens().Open<game::InGameScreen>();

	// 部屋と、プレイヤーの狼と、それを追うカメラを作る
	fangEngine::gameObject::GameObjectManager& gameObjectManager = application.GetGameObjectManager();
	gameObjectManager.CreateObject<game::Room>(L"Assets/Parameters/Stage/Room.stage.json");

	// プレイヤーの狼を作る。PlayerControllerを渡すことで、入力で操作できるようになる
	std::unique_ptr<game::PlayerController> playerController = std::make_unique<game::PlayerController>(application.GetActions(), application.GetMainView());
	const game::Wolf* playerWolf = gameObjectManager.CreateObject<game::Wolf>(std::move(playerController), L"Assets/Parameters/Character/PlayerWolf.character.json", game::enCollisionLayer_Player, game::enCollisionLayer_PlayerAttack, fangEngine::core::Vector3::ZERO);

	// プレイヤーの狼を追って噛みつく敵の狼を、プレイヤーの前に置く
	gameObjectManager.CreateObject<game::Wolf>(std::make_unique<game::EnemyController>(*playerWolf), L"Assets/Parameters/Character/EnemyWolf.character.json", game::enCollisionLayer_Enemy, game::enCollisionLayer_EnemyAttack, fangEngine::core::Vector3(0.0f, 0.0f, 3.0f));

	// カメラに、入力、描画ビュー、追う対象を渡す
	gameObjectManager.CreateObject<game::FreeLookCamera>(application.GetActions(), application.GetMainView(), *playerWolf);

	// プレイヤーのHPをHPバーへ押し込む
	gameObjectManager.CreateObject<game::InGameUI>(uiContext, *playerWolf);

	if (application.Run() == false) return EXIT_FAILURE;

	return 0;
}
