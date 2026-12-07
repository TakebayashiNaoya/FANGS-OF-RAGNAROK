/**
 * @file Sweep.cpp
 * @brief スイープの実装
 */
#include "Sweep.h"
#include "Physics/Collision/NearestPoint.h"
#include "Physics/Collision/ConservativeAdvancement.h"


namespace fangEngine::physics
{
	namespace
	{
		// 接点は相手の表面に取る(相手の芯から、半径ぶん法線の向きへ)
		SweepHit MakeHit(const AdvanceResult& result, float targetRadius)
		{
			return SweepHit{ result.time, result.corePoints.pointB + result.normal * targetRadius, result.normal };
		}
	}


	bool SweepSphereCapsule(const WorldSphere& moving, const core::Vector3& displacement, const WorldCapsule& target, SweepHit& hit)
	{
		const auto nearestPointsAt = [&](const core::Vector3& offset) {
			const core::Vector3 center = moving.center + offset;
			return NearestPoints{ center, FindNearestPointOnSegment(center, target.pointA, target.pointB) };
		};

		AdvanceResult result;
		if (AdvanceConservatively(displacement, moving.radius + target.radius, nearestPointsAt, result) == false) return false;

		hit = MakeHit(result, target.radius);
		return true;
	}


	bool SweepCapsuleCapsule(const WorldCapsule& moving, const core::Vector3& displacement, const WorldCapsule& target, SweepHit& hit)
	{
		const auto nearestPointsAt = [&](const core::Vector3& offset) {
			return FindNearestPointsBetweenSegments(moving.pointA + offset, moving.pointB + offset, target.pointA, target.pointB);
		};

		AdvanceResult result;
		if (AdvanceConservatively(displacement, moving.radius + target.radius, nearestPointsAt, result) == false) return false;

		hit = MakeHit(result, target.radius);
		return true;
	}


	bool SweepCapsuleBox(const WorldCapsule& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit)
	{
		const auto nearestPointsAt = [&](const core::Vector3& offset) {
			return FindNearestPointsBetweenSegmentAndBox(moving.pointA + offset, moving.pointB + offset, target);
		};

		// 箱は半径がないので、カプセルの半径だけ
		AdvanceResult result;
		if (AdvanceConservatively(displacement, moving.radius, nearestPointsAt, result) == false) return false;

		hit = MakeHit(result, 0.0f);
		return true;
	}
} // namespace fangEngine::physics
