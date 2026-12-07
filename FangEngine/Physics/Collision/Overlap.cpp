/**
 * @file Overlap.cpp
 * @brief 重なりを調べる関数の実装
 * @details 箱とメッシュの組は分離軸で調べる。
 * ほかは芯どうしの最近点を出し、その距離を半径の和と比べる。
 */
#include "Overlap.h"
#include "Physics/Collision/NearestPoint.h"
#include "Physics/Collision/SeparatingAxis.h"


namespace fangEngine::physics
{
	namespace
	{
		bool IsWithin(const core::Vector3& pointA, const core::Vector3& pointB, float radiusSum)
		{
			return core::LengthSquared(pointB - pointA) <= radiusSum * radiusSum;
		}
	}


	bool OverlapSphereSphere(const WorldSphere& sphereA, const WorldSphere& sphereB)
	{
		return IsWithin(sphereA.center, sphereB.center, sphereA.radius + sphereB.radius);
	}


	bool OverlapSphereCapsule(const WorldSphere& sphere, const WorldCapsule& capsule)
	{
		const core::Vector3 nearest = FindNearestPointOnSegment(sphere.center, capsule.pointA, capsule.pointB);
		return IsWithin(sphere.center, nearest, sphere.radius + capsule.radius);
	}


	bool OverlapSphereBox(const WorldSphere& sphere, const WorldBox& box)
	{
		const core::Vector3 nearest = FindNearestPointOnBox(sphere.center, box);
		return IsWithin(sphere.center, nearest, sphere.radius);
	}


	bool OverlapSphereMesh(const WorldSphere& sphere, const WorldMesh& mesh)
	{
		const Bounds sphereBounds = ComputeBounds(sphere);
		for (const WorldTriangle& triangle : mesh.triangles) {
			if (Intersects(sphereBounds, ComputeBounds(triangle)) == false) continue;
			if (IsWithin(sphere.center, FindNearestPointOnTriangle(sphere.center, triangle), sphere.radius)) return true;
		}
		return false;
	}


	bool OverlapCapsuleCapsule(const WorldCapsule& capsuleA, const WorldCapsule& capsuleB)
	{
		const NearestPoints points = FindNearestPointsBetweenSegments(capsuleA.pointA, capsuleA.pointB, capsuleB.pointA, capsuleB.pointB);
		return IsWithin(points.pointA, points.pointB, capsuleA.radius + capsuleB.radius);
	}


	bool OverlapCapsuleBox(const WorldCapsule& capsule, const WorldBox& box)
	{
		// 箱は半径を持たないため、カプセルの半径だけと比べる
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(capsule.pointA, capsule.pointB, box);
		return IsWithin(points.pointA, points.pointB, capsule.radius);
	}


	bool OverlapCapsuleMesh(const WorldCapsule& capsule, const WorldMesh& mesh)
	{
		const Bounds capsuleBounds = ComputeBounds(capsule);
		for (const WorldTriangle& triangle : mesh.triangles) {
			if (Intersects(capsuleBounds, ComputeBounds(triangle)) == false) continue;
			const NearestPoints points = FindNearestPointsBetweenSegmentAndTriangle(capsule.pointA, capsule.pointB, triangle);
			if (IsWithin(points.pointA, points.pointB, capsule.radius)) return true;
		}
		return false;
	}


	bool OverlapBoxBox(const WorldBox& boxA, const WorldBox& boxB)
	{
		const ConvexBox convexA = MakeConvexBox(boxA);
		const ConvexBox convexB = MakeConvexBox(boxB);
		return OverlapConvex(convexA.ToConvexShape(), convexB.ToConvexShape());
	}


	bool OverlapBoxMesh(const WorldBox& box, const WorldMesh& mesh)
	{
		const ConvexBox convexBox = MakeConvexBox(box);
		const Bounds boxBounds = ComputeBounds(box);
		for (const WorldTriangle& triangle : mesh.triangles) {
			if (Intersects(boxBounds, ComputeBounds(triangle)) == false) continue;
			const ConvexTriangle convexTriangle = MakeConvexTriangle(triangle);
			if (OverlapConvex(convexBox.ToConvexShape(), convexTriangle.ToConvexShape())) return true;
		}
		return false;
	}


	bool OverlapMeshMesh(const WorldMesh& meshA, const WorldMesh& meshB)
	{
		const Bounds boundsB = ComputeBounds(meshB);
		for (const WorldTriangle& triangleA : meshA.triangles) {
			const Bounds boundsA = ComputeBounds(triangleA);
			if (Intersects(boundsA, boundsB) == false) continue;

			const ConvexTriangle convexA = MakeConvexTriangle(triangleA);
			for (const WorldTriangle& triangleB : meshB.triangles) {
				if (Intersects(boundsA, ComputeBounds(triangleB)) == false) continue;
				const ConvexTriangle convexB = MakeConvexTriangle(triangleB);
				if (OverlapConvex(convexA.ToConvexShapeWithSideNormals(), convexB.ToConvexShapeWithSideNormals())) return true;
			}
		}
		return false;
	}
} // namespace fangEngine::physics
