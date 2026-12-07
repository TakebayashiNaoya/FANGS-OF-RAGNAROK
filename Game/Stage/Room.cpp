/**
 * @file Room.cpp
 * @brief 床1枚と壁4枚の箱で作った部屋の実装
 */
#include "Room.h"
#include <iterator>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Physics/PhysicsWorld.h"
#include "CollisionLayer.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr const wchar_t* BOX_MODEL_FILE_PATH = L"Assets/Models/Box/Box.fmodel"; // 1辺1mの箱

		constexpr float INNER_SIZE  = 20.0f;
		constexpr float WALL_HEIGHT = 2.0f;
		constexpr float THICKNESS   = 0.5f;
		constexpr float OUTER_SIZE  = INNER_SIZE + THICKNESS * 2.0f;
		constexpr float WALL_OFFSET = (INNER_SIZE + THICKNESS) * 0.5f; // 原点から壁の真ん中まで

		struct BoxPlacement
		{
			core::Vector3 center;
			core::Vector3 size;
		};

		// 南北の壁を外側の幅まで伸ばし、角のすき間を埋める
		constexpr BoxPlacement BOX_PLACEMENTS[] = {
			{ { 0.0f, -THICKNESS * 0.5f, 0.0f },           { OUTER_SIZE, THICKNESS, OUTER_SIZE } },
			{ { 0.0f, WALL_HEIGHT * 0.5f, WALL_OFFSET },   { OUTER_SIZE, WALL_HEIGHT, THICKNESS } },
			{ { 0.0f, WALL_HEIGHT * 0.5f, -WALL_OFFSET },  { OUTER_SIZE, WALL_HEIGHT, THICKNESS } },
			{ { WALL_OFFSET, WALL_HEIGHT * 0.5f, 0.0f },   { THICKNESS, WALL_HEIGHT, INNER_SIZE } },
			{ { -WALL_OFFSET, WALL_HEIGHT * 0.5f, 0.0f },  { THICKNESS, WALL_HEIGHT, INNER_SIZE } },
		};
	}


	void Room::Awake()
	{
		static_assert(std::size(BOX_PLACEMENTS) == BOX_COUNT);

		physics::PhysicsWorld& physicsWorld = physics::PhysicsWorld::GetInstance();

		for (size_t i = 0; i < BOX_COUNT; ++i) {
			const BoxPlacement& placement = BOX_PLACEMENTS[i];
			const physics::ColliderId id = physicsWorld.CreateBox(enCollisionLayer_Stage, this, placement.center, core::Quaternion::IDENTITY, placement.size, core::Vector3::ONE);
			m_colliders[i].Reset(physicsWorld, id);
			m_modelRenders[i].Initialize(BOX_MODEL_FILE_PATH);
		}
	}


	void Room::Start()
	{
		// 1mの箱のモデルを、当たりと同じ大きさに引き伸ばす
		for (size_t i = 0; i < BOX_COUNT; ++i) {
			const BoxPlacement& placement = BOX_PLACEMENTS[i];
			m_modelRenders[i].SetTransform(placement.center, core::Quaternion::IDENTITY, placement.size);
			m_modelRenders[i].Start();
		}
	}
} // namespace game
