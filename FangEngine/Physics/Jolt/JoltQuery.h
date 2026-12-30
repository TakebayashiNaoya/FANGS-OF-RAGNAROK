/**
 * @file JoltQuery.h
 * @brief Joltのレイ・スイープ・重なりを呼ぶ関数。Joltの型を持つため、Physics/の.cppだけが読む。
 */
#pragma once
#include <cstdint>
#include <optional>
#include <span>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	// レイヤーの表と無視するボディから、Joltの問い合わせに渡すフィルターを作る。
	struct QueryFilter
	{
		QueryFilter(const JPH::PhysicsSystem& physicsSystem, std::uint8_t layer, BodyId ignoredBody = BodyId{});

		JPH::DefaultBroadPhaseLayerFilter	broadPhaseLayerFilter;
		JPH::DefaultObjectLayerFilter		objectLayerFilter;
		JPH::IgnoreSingleBodyFilter			bodyFilter;	// 無効なIDならどの本体とも一致せず、何も無視しない。
	};


	/**
	 * @brief レイキャスト。
	 * @details 返り値は「std::optional<HitResult>」のため「const auto」で受け取るのを推奨。
	 */
	std::optional<HitResult> RaycastNearest(const JPH::PhysicsSystem& physicsSystem, JPH::Vec3Arg start, JPH::Vec3Arg movement, const QueryFilter& filter);

	std::optional<HitResult> SweepNearest(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg start, JPH::Vec3Arg movement, const QueryFilter& filter);

	int SweepAll(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg start, JPH::Vec3Arg movement, const QueryFilter& filter, std::span<HitResult> results);

	int OverlapAll(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg transform, const QueryFilter& filter, std::span<HitResult> results);
} // namespace fangEngine::physics
