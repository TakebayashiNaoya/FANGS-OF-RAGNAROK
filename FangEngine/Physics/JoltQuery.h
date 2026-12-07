/**
 * @file JoltQuery.h
 * @brief Joltのレイ・スイープ・重なりを呼ぶ関数。Joltの型を持つため、Physics/の.cppだけが読む
 */
#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <cstdint>
#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	// 層の表から、Joltの問い合わせに渡すフィルターを作る
	struct QueryFilter
	{
		QueryFilter(const JPH::PhysicsSystem& physicsSystem, std::uint8_t layer);

		JPH::DefaultBroadPhaseLayerFilter broadPhaseLayerFilter;
		JPH::DefaultObjectLayerFilter     objectLayerFilter;
	};


	// startからmovementの先までで、いちばん近い1つ。movementは向き×長さ
	bool RaycastNearest(const JPH::PhysicsSystem& physicsSystem, JPH::Vec3Arg start, JPH::Vec3Arg movement, const QueryFilter& filter, HitResult& result);
} // namespace fangEngine::physics
