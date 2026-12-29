/**
 * @file LoadingScene.cpp
 * @brief レベルを読み、戦闘の物を作るシーンの実装
 */
#include "LoadingScene.h"

#include <memory>
#include <string>
#include <vector>

#include "Core/Log.h"

#include "Level/LevelManager.h"

#include "GameObject/GameObjectManager.h"
#include "GameObject/ObjectRef.h"

#include "Scene/SceneManager.h"

#include "Stage/Room.h"
#include "Character/Player/PlayerController.h"
#include "Character/Enemy/EnemyController.h"
#include "Character/Wolf/Wolf.h"
#include "CollisionLayer.h"
#include "Camera/FreeLookCamera.h"
#include "UI/InGameUI.h"
#include "Battle/BattleManager.h"
#include "InGameScene.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr const wchar_t* ROOM_PARAMETER_FILE_PATH        = L"Assets/Parameters/Stage/Room.stage.json";
		constexpr const wchar_t* PLAYER_WOLF_PARAMETER_FILE_PATH = L"Assets/Parameters/Character/PlayerWolf.character.json";
		constexpr const wchar_t* ENEMY_WOLF_PARAMETER_FILE_PATH  = L"Assets/Parameters/Character/EnemyWolf.character.json";
	}


	void LoadingScene::OnEnter()
	{
		GetLevelManager().Load(m_levelFilePath);
	}


	void LoadingScene::OnUpdate()
	{
		const level::LevelJson* levelJson = GetLevelManager().GetLoadedLevel();
		if (levelJson == nullptr) return;

		gameObject::GameObjectManager& gameObjectManager = GetGameObjectManager();

		// 置く物を並び順に作る。後の物には、先に作った物を相手として渡す
		const Wolf* playerWolf = nullptr;
		std::vector<gameObject::ObjectRef<const Character>> enemyWolves;
		for (const level::LevelObjectData& objectData : levelJson->objects) {
			if (objectData.name == "Room") {
				gameObjectManager.CreateObject<Room>(ROOM_PARAMETER_FILE_PATH);
			}
			else if (objectData.name == "PlayerWolf") {
				std::unique_ptr<PlayerController> playerController = std::make_unique<PlayerController>(GetActions(), GetMainView());
				playerWolf = gameObjectManager.CreateObject<Wolf>(std::move(playerController), PLAYER_WOLF_PARAMETER_FILE_PATH, enCollisionLayer_Player, enCollisionLayer_PlayerAttack, objectData.position, objectData.rotation, nullptr);
			}
			else if (objectData.name == "EnemyWolf") {
				// 狙う相手を渡すため、プレイヤーを先に書く
				if (playerWolf == nullptr) {
					core::Fatal(L"Battle.level.jsonで、EnemyWolfより前にPlayerWolfを書いてください。");
				}
				std::unique_ptr<EnemyController> enemyController = std::make_unique<EnemyController>();
				enemyWolves.push_back(*gameObjectManager.CreateObject<Wolf>(std::move(enemyController), ENEMY_WOLF_PARAMETER_FILE_PATH, enCollisionLayer_Enemy, enCollisionLayer_EnemyAttack, objectData.position, objectData.rotation, playerWolf));
			}
			else {
				const std::wstring name(objectData.name.begin(), objectData.name.end());
				core::Fatal((L"レベルに知らないnameがあります: " + name).c_str());
			}
		}

		// 位置を持たない物は、プレイヤーと敵がそろってから作る
		gameObjectManager.CreateObject<FreeLookCamera>(GetActions(), GetMainView(), *playerWolf);
		gameObjectManager.CreateObject<InGameUI>(GetUIContext(), *playerWolf);
		gameObjectManager.CreateObject<BattleManager>(GetSceneManager(), *playerWolf, enemyWolves);

		GetSceneManager().RequestChange<InGameScene>();
	}
} // namespace game
