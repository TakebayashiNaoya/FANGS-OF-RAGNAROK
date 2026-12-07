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

		bool IsOnEdge(const core::Vector3& point, const core::Vector3& edgeStart, const core::Vector3& edgeEnd)
		{
			return core::LengthSquared(point - FindNearestPointOnSegment(point, edgeStart, edgeEnd)) <= CONTACT_TOLERANCE * CONTACT_TOLERANCE;
		}

		/**
		 * @brief 最近点が乗っている辺がどれも平らなら、三角形の面の法線を動く側へ向けて返す
		 * @details 面の中なら乗っている辺がないので、面の法線になる。
		 * 床の継ぎ目の辺は、隣の三角形から見ると少し傾いた法線になり、床に沿う移動でも近づくと判断されるため。
		 */
		core::Vector3 ChooseTriangleNormal(const WorldTriangle& triangle, std::uint8_t flatEdgeMask, const core::Vector3& pointOnTriangle, const core::Vector3& separationNormal)
		{
			const bool isOnEdges[3] = {
				IsOnEdge(pointOnTriangle, triangle.pointA, triangle.pointB),
				IsOnEdge(pointOnTriangle, triangle.pointB, triangle.pointC),
				IsOnEdge(pointOnTriangle, triangle.pointC, triangle.pointA),
			};
			const std::uint8_t edgeBits[3] = { FLAT_EDGE_AB, FLAT_EDGE_BC, FLAT_EDGE_CA };
			for (int edge = 0; edge < 3; ++edge) {
				if (isOnEdges[edge] && (flatEdgeMask & edgeBits[edge]) == 0) return separationNormal;
			}

			const core::Vector3 faceNormal = core::Normalize(core::Cross(triangle.pointB - triangle.pointA, triangle.pointC - triangle.pointA));
			// 潰れた三角形は面の向きがない
			if (core::LengthSquared(faceNormal) == 0.0f) return separationNormal;
			return core::Dot(faceNormal, separationNormal) < 0.0f ? -faceNormal : faceNormal;
		}

		/**
		 * @brief 三角形ごとに保守的前進し、いちばん早く当たる三角形を取る
		 * @param nearestPointsOn (const WorldTriangle&) を受け取り、AdvanceConservativelyに渡す関数を返す
		 */
		template <typename TFunction>
		bool SweepAgainstTriangles(const Bounds& movingBounds, const core::Vector3& displacement, float radius, const WorldMesh& target, TFunction&& nearestPointsOn, SweepHit& hit)
		{
			const Bounds searchBounds = ComputeSweepBounds(movingBounds, displacement);

			bool isHit = false;
			for (size_t index = 0; index < target.triangles.size(); ++index) {
				const WorldTriangle& triangle = target.triangles[index];
				if (Intersects(searchBounds, ComputeBounds(triangle)) == false) continue;

				const std::uint8_t flatEdgeMask = target.flatEdgeMasks[index];
				const auto normalAt = [&](const NearestPoints& corePoints, const core::Vector3& separationNormal) {
					return ChooseTriangleNormal(triangle, flatEdgeMask, corePoints.pointB, separationNormal);
				};

				// 三角形は半径がないので、動く側の半径だけ
				AdvanceResult result;
				if (AdvanceConservatively(displacement, radius, nearestPointsOn(triangle), normalAt, result) == false) continue;
				if (isHit && hit.moveRatio <= result.moveRatio) continue;

				hit = MakeHit(result, 0.0f);
				isHit = true;
			}
			return isHit;
		}

		// 三角形ごとに分離軸で解き、いちばん早く当たる三角形を取る
		bool SweepConvexAgainstTriangles(const ConvexShape& moving, const Bounds& movingBounds, const core::Vector3& displacement, const WorldMesh& target, SweepHit& hit)
		{
			const Bounds searchBounds = ComputeSweepBounds(movingBounds, displacement);

			bool isHit = false;
			for (const WorldTriangle& triangle : target.triangles) {
				if (Intersects(searchBounds, ComputeBounds(triangle)) == false) continue;

				const ConvexTriangle convex = MakeConvexTriangle(triangle);
				SweepHit triangleHit;
				if (SweepConvex(moving, displacement, convex.ToConvexShape(), triangleHit) == false) continue;
				if (isHit && hit.moveRatio <= triangleHit.moveRatio) continue;

				hit = triangleHit;
				isHit = true;
			}
			return isHit;
		}
	}


	Bounds ComputeSweepBounds(const Bounds& start, const core::Vector3& displacement)
	{
		const Bounds path = Merge(start, Bounds{ start.minimum + displacement, start.maximum + displacement });
		const core::Vector3 margin{ CONTACT_TOLERANCE, CONTACT_TOLERANCE, CONTACT_TOLERANCE };
		return Bounds{ path.minimum - margin, path.maximum + margin };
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


	bool SweepSphereMesh(const WorldSphere& moving, const core::Vector3& displacement, const WorldMesh& target, SweepHit& hit)
	{
		const auto nearestPointsOn = [&](const WorldTriangle& triangle) {
			return [&moving, &triangle](const core::Vector3& offset) {
				const core::Vector3 center = moving.center + offset;
				return NearestPoints{ center, FindNearestPointOnTriangle(center, triangle) };
			};
		};
		return SweepAgainstTriangles(ComputeBounds(moving), displacement, moving.radius, target, nearestPointsOn, hit);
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


	bool SweepCapsuleMesh(const WorldCapsule& moving, const core::Vector3& displacement, const WorldMesh& target, SweepHit& hit)
	{
		const auto nearestPointsOn = [&](const WorldTriangle& triangle) {
			return [&moving, &triangle](const core::Vector3& offset) {
				return FindNearestPointsBetweenSegmentAndTriangle(moving.pointA + offset, moving.pointB + offset, triangle);
			};
		};
		return SweepAgainstTriangles(ComputeBounds(moving), displacement, moving.radius, target, nearestPointsOn, hit);
	}


	bool SweepBoxBox(const WorldBox& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit)
	{
		const ConvexBox convexMoving = MakeConvexBox(moving);
		const ConvexBox convexTarget = MakeConvexBox(target);
		return SweepConvex(convexMoving.ToConvexShape(), displacement, convexTarget.ToConvexShape(), hit);
	}


	bool SweepBoxMesh(const WorldBox& moving, const core::Vector3& displacement, const WorldMesh& target, SweepHit& hit)
	{
		const ConvexBox convexMoving = MakeConvexBox(moving);
		return SweepConvexAgainstTriangles(convexMoving.ToConvexShape(), ComputeBounds(moving), displacement, target, hit);
	}


	bool SweepMeshMesh(const WorldMesh& moving, const core::Vector3& displacement, const WorldMesh& target, SweepHit& hit)
	{
		// 面の中の辺の法線は足さない。それが要る同じ平面の組は、当てないため
		bool isHit = false;
		for (const WorldTriangle& triangle : moving.triangles) {
			const ConvexTriangle convexMoving = MakeConvexTriangle(triangle);
			SweepHit triangleHit;
			if (SweepConvexAgainstTriangles(convexMoving.ToConvexShape(), ComputeBounds(triangle), displacement, target, triangleHit) == false) continue;
			if (isHit && hit.moveRatio <= triangleHit.moveRatio) continue;

			hit = triangleHit;
			isHit = true;
		}
		return isHit;
	}
} // namespace fangEngine::physics
