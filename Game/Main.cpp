/**
 * @file Main.cpp
 * @brief メイン関数の実装
 */
#include <cstdlib>

#include "Application.h"

#include "Core/Memory/Memory.h"

#include "Audio/AudioSystem.h"

#include "Scene/SceneManager.h"

#include "CollisionLayer.h"
#include "Character/CharacterStatus.h"
#include "Stage/Room.h"
#include "UI/InGameScreen.h"
#include "Scene/TitleScene.h"


int main()
{
	// Applicationのメンバが作られるときに使うため、先に作る。
	// Applicationが壊れるときにも使うため消さず、片付けはOSに任せる。
	fangEngine::core::Memory::CreateInstance();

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

	// 画面は起動のときに全部作り、終了まで持つ。開くのはシーンがする
	application.GetUIContext().AddUIScreen<game::InGameScreen>(L"Assets/UI/InGame.layout.json");

	// タイトルから始める
	application.GetSceneManager().RequestChange<game::TitleScene>();

	if (application.Run() == false) return EXIT_FAILURE;

	return 0;
}
