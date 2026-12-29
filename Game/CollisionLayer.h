/**
 * @file CollisionLayer.h
 * @brief ゲームで使う当たり判定のレイヤー
 */
#pragma once
#include <cstdint>

#include "Physics/PhysicsWorld.h"


namespace game
{
	enum EnCollisionLayer : std::uint8_t
	{
		enCollisionLayer_Stage,
		enCollisionLayer_Player,
		enCollisionLayer_Enemy,
		enCollisionLayer_PlayerAttack,
		enCollisionLayer_EnemyAttack,
	};


	/** @brief 当たり判定のレイヤーどうしで当たる組を表に書く。起動のとき1回だけ呼ぶ */
	inline void SetUpCollisionLayers(fangEngine::physics::PhysicsWorld& physicsWorld)
	{
		physicsWorld.SetLayersCollide(enCollisionLayer_Stage, enCollisionLayer_Player, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_Stage, enCollisionLayer_Enemy, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_Player, enCollisionLayer_Enemy, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_PlayerAttack, enCollisionLayer_Enemy, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_EnemyAttack, enCollisionLayer_Player, true);
	}
} // namespace game
