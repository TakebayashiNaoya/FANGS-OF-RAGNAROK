/**
 * @file CollisionLayer.h
 * @brief ゲームで使う当たりの層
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
	};


	/**
	 * @brief 当たる層の組を表に書く
	 * @details 起動のとき1回だけ呼ぶ。
	 */
	inline void SetUpCollisionLayers()
	{
		fangEngine::physics::PhysicsWorld& physicsWorld = fangEngine::physics::PhysicsWorld::GetInstance();
		physicsWorld.SetLayersCollide(enCollisionLayer_Stage, enCollisionLayer_Player, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_Stage, enCollisionLayer_Enemy, true);
		physicsWorld.SetLayersCollide(enCollisionLayer_Player, enCollisionLayer_Enemy, true);
	}
} // namespace game
