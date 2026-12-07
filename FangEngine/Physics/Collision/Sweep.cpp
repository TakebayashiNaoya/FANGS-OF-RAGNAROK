/**
 * @file Sweep.cpp
 * @brief スイープの実装
 */
#include "Sweep.h"
#include <cmath>
#include "Core/Math/Math.h"
#include "Physics/Collision/NearestPoint.h"
#include "Physics/Collision/ConservativeAdvancement.h"
#include "Physics/Collision/SeparatingAxis.h"


namespace fangEngine::physics
{
	namespace
	{
		// 接点は相手の表面に取る(相手の芯から、半径ぶん法線の向きへ)
		SweepHit MakeHit(const AdvanceResult& result, float targetRadius)
		{
			return SweepHit{ result.moveRatio, result.corePoints.pointB + result.normal * targetRadius, result.normal };
		}
	}


	bool SweepSphereSphere(const WorldSphere& moving, const core::Vector3& displacement, const WorldSphere& target, SweepHit& hit)
	{
		// 中心の距離が半径の和になる割合を、2次方程式で直接解く。
		// |separation + displacement × t|² = radiusSum² を a t² + 2 halfB t + c = 0 に直す。
		const core::Vector3 separation = moving.center - target.center;
		const float radiusSum = moving.radius + target.radius;
		const float a = core::LengthSquared(displacement);
		const float halfB = core::Dot(separation, displacement);
		const float c = core::LengthSquared(separation) - radiusSum * radiusSum;

		// 近づいていなければ当たらない。動かないときもここで抜ける
		if (halfB >= 0.0f) return false;

		float moveRatio = 0.0f;
		if (c > 0.0f) {
			const float discriminant = halfB * halfB - a * c;
			if (discriminant < 0.0f) return false;

			moveRatio = (-halfB - std::sqrt(discriminant)) / a;
			if (moveRatio > 1.0f) return false;
		}
		// 中心どうしが重なると法線が決まらないので、保守的前進と同じく外れにする
		else if (core::Length(separation) < core::NEARLY_EQUAL_TOLERANCE) {
			return false;
		}

		const core::Vector3 normal = core::Normalize(separation + displacement * moveRatio);
		hit = SweepHit{ moveRatio, target.center + normal * target.radius, normal };
		return true;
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


	bool SweepSphereBox(const WorldSphere& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit)
	{
		const auto nearestPointsAt = [&](const core::Vector3& offset) {
			const core::Vector3 center = moving.center + offset;
			return NearestPoints{ center, FindNearestPointOnBox(center, target) };
		};

		// 箱は半径がないので、球の半径だけ
		AdvanceResult result;
		if (AdvanceConservatively(displacement, moving.radius, nearestPointsAt, result) == false) return false;

		hit = MakeHit(result, 0.0f);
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


	bool SweepBoxBox(const WorldBox& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit)
	{
		const ConvexBox convexMoving = MakeConvexBox(moving);
		const ConvexBox convexTarget = MakeConvexBox(target);
		return SweepConvex(convexMoving.ToConvexShape(), displacement, convexTarget.ToConvexShape(), hit);
	}
} // namespace fangEngine::physics
