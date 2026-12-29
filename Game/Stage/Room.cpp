/**
 * @file Room.cpp
 * @brief 床1枚と壁4枚の箱で作った部屋の実装
 */
#include "Room.h"

#include <iterator>

#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"

#include "Resource/ResourceManager.h"
#include "Resource/Model/Model.h"

#include "Render/Scene/ModelInitData.h"
#include "Render/Scene/RenderScene.h"

#include "Physics/PhysicsWorld.h"

#include "CollisionLayer.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float INNER_SIZE	= 20.0f;
		constexpr float WALL_HEIGHT	= 2.0f;
		constexpr float THICKNESS	= 0.5f;
		constexpr float OUTER_SIZE	= INNER_SIZE + THICKNESS * 2.0f;
		constexpr float WALL_OFFSET	= (INNER_SIZE + THICKNESS) * 0.5f;	// 原点から壁の真ん中まで

		struct BoxPlacement
		{
			core::Vector3	center;
			core::Vector3	size;
		};

		// 南北の壁を外側の幅まで伸ばし、角のすき間を埋める
		constexpr BoxPlacement BOX_PLACEMENTS[] = {
			{ { 0.0f, -THICKNESS * 0.5f, 0.0f },			{ OUTER_SIZE, THICKNESS, OUTER_SIZE } },
			{ { 0.0f, WALL_HEIGHT * 0.5f, WALL_OFFSET },	{ OUTER_SIZE, WALL_HEIGHT, THICKNESS } },
			{ { 0.0f, WALL_HEIGHT * 0.5f, -WALL_OFFSET },	{ OUTER_SIZE, WALL_HEIGHT, THICKNESS } },
			{ { WALL_OFFSET, WALL_HEIGHT * 0.5f, 0.0f },	{ THICKNESS, WALL_HEIGHT, INNER_SIZE } },
			{ { -WALL_OFFSET, WALL_HEIGHT * 0.5f, 0.0f },	{ THICKNESS, WALL_HEIGHT, INNER_SIZE } },
		};
	}


	void Room::Start()
	{
		static_assert(std::size(BOX_PLACEMENTS) == BOX_COUNT);

		physics::PhysicsWorld& physicsWorld = GetPhysicsWorld();
		const resource::ResourceManager& resourceManager = GetResourceManager();
		const StageParameter& parameter = resourceManager.FindResourceBank<StageParameterBank>().Find(m_parameterFilePath);
		const resource::Model& boxModel = resourceManager.GetModel(parameter.boxModelFilePath);
		for (std::size_t i = 0; i < BOX_COUNT; ++i) {
			const BoxPlacement& placement = BOX_PLACEMENTS[i];
			m_colliders[i] = physicsWorld.CreateStaticBox(enCollisionLayer_Stage, placement.center, core::Quaternion::IDENTITY, placement.size);

			// 1mの箱のモデルを、当たりと同じ大きさに引き伸ばす
			render::ModelInitData modelInitData{};
			modelInitData.model = &boxModel;
			m_modelRenders[i] = GetRenderScene().CreateModelRender(modelInitData);
			m_modelRenders[i]->SetTransform(placement.center, core::Quaternion::IDENTITY, placement.size);
		}
	}
} // namespace game
