/**
 * @file JoltQuery.cpp
 * @brief Joltのレイ・スイープ・重なりを呼ぶ関数の実装
 */
#include "JoltQuery.h"
#include "Physics/PhysicsWorldImpl.h"
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>


namespace fangEngine::physics
{
	QueryFilter::QueryFilter(const JPH::PhysicsSystem& physicsSystem, std::uint8_t layer, BodyId ignoredBody)
		: broadPhaseLayerFilter(physicsSystem.GetDefaultBroadPhaseLayerFilter(layer))
		, objectLayerFilter(physicsSystem.GetDefaultLayerFilter(layer))
		, bodyFilter(ToJoltBodyId(ignoredBody))
	{
	}


	std::optional<HitResult> RaycastNearest(const JPH::PhysicsSystem& physicsSystem, JPH::Vec3Arg start, JPH::Vec3Arg movement, const QueryFilter& filter)
	{
		const JPH::RRayCast ray(start, movement);
		JPH::RayCastResult hit;
		const bool isHit = physicsSystem.GetNarrowPhaseQuery().CastRay(ray, hit, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		if (isHit == false) return std::nullopt;

		const JPH::RVec3 position = ray.GetPointOnRay(hit.mFraction);
		// レイの結果には面の向きがないため、本体を引いて形から出す
		const JPH::BodyLockRead lock(physicsSystem.GetBodyLockInterface(), hit.mBodyID);
		HitResult result;
		result.distance = hit.mFraction * movement.Length();
		result.position = ToVector3(position);
		result.normal = ToVector3(lock.GetBody().GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, position));
		result.body = BodyId{ hit.mBodyID.GetIndexAndSequenceNumber() };
		result.owner = ToOwner(lock.GetBody().GetUserData());
		return result;
	}
} // namespace fangEngine::physics
