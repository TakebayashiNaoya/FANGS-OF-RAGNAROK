/**
 * @file Raycast.cpp
 * @brief レイキャストの実装
 */
#include "Raycast.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <utility>
#include "Core/Math/Math.h"
#include "Physics/Collision/NearestPoint.h"


namespace fangEngine::physics
{
	bool RaycastSphere(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldSphere& sphere, RaycastHit& hit)
	{
		// |offset + direction × t|² = radius² を t² + 2 halfB t + c = 0 に直す
		const core::Vector3 offset = start - sphere.center;
		const float halfB = core::Dot(offset, direction);
		const float c = core::LengthSquared(offset) - sphere.radius * sphere.radius;

		if (c < 0.0f) return false;
		if (halfB > 0.0f) return false;

		const float discriminant = halfB * halfB - c;
		if (discriminant < 0.0f) return false;

		const float distance = -halfB - std::sqrt(discriminant);
		if (distance > maxDistance) return false;

		const core::Vector3 position = start + direction * distance;
		hit = RaycastHit{ distance, position, core::Normalize(position - sphere.center) };
		return true;
	}


	bool RaycastCapsule(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldCapsule& capsule, RaycastHit& hit)
	{
		if (core::LengthSquared(start - FindNearestPointOnSegment(start, capsule.pointA, capsule.pointB)) < capsule.radius * capsule.radius) return false;

		// カプセルは円柱の側面と両端の球を合わせた形なので、いちばん近い当たりを取る
		bool isHit = false;
		const auto keepNearest = [&](const RaycastHit& candidate) {
			if (isHit && hit.distance <= candidate.distance) return;
			hit = candidate;
			isHit = true;
		};

		RaycastHit candidate;
		if (RaycastSphere(start, direction, maxDistance, WorldSphere{ capsule.pointA, capsule.radius }, candidate)) keepNearest(candidate);
		if (RaycastSphere(start, direction, maxDistance, WorldSphere{ capsule.pointB, capsule.radius }, candidate)) keepNearest(candidate);

		// 側面は、芯に垂直な成分だけで球と同じ2次方程式を解く
		const core::Vector3 segment = capsule.pointB - capsule.pointA;
		const float segmentLength = core::Length(segment);
		if (segmentLength < core::NEARLY_EQUAL_TOLERANCE) return isHit;

		const core::Vector3 axis = segment / segmentLength;
		const core::Vector3 offset = start - capsule.pointA;
		const core::Vector3 offsetAcross = offset - axis * core::Dot(offset, axis);
		const core::Vector3 directionAcross = direction - axis * core::Dot(direction, axis);
		const float a = core::LengthSquared(directionAcross);
		const float halfB = core::Dot(offsetAcross, directionAcross);
		const float c = core::LengthSquared(offsetAcross) - capsule.radius * capsule.radius;

		// 芯と平行なレイと、端の球の先から入るレイは、側面より先に端の球に当たる
		if (a < core::NEARLY_EQUAL_TOLERANCE || c < 0.0f || halfB > 0.0f) return isHit;

		const float discriminant = halfB * halfB - a * c;
		if (discriminant < 0.0f) return isHit;

		const float distance = (-halfB - std::sqrt(discriminant)) / a;
		if (distance > maxDistance) return isHit;

		const float alongAxis = core::Dot(offset + direction * distance, axis);
		if (alongAxis < 0.0f || alongAxis > segmentLength) return isHit;

		keepNearest(RaycastHit{ distance, start + direction * distance, core::Normalize(offsetAcross + directionAcross * distance) });
		return isHit;
	}


	bool RaycastBox(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldBox& box, RaycastHit& hit)
	{
		// スラブ法。軸ごとに、2枚の面の間に入る距離と出る距離を出し、
		// 入る距離のいちばん遠いものが、出る距離のいちばん近いもの以下なら当たり
		const core::Vector3 axes[3] = { box.axisX, box.axisY, box.axisZ };
		const float halfSizes[3] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };
		const core::Vector3 offset = start - box.center;

		float enterDistance = -FLT_MAX;
		float exitDistance = FLT_MAX;
		core::Vector3 enterNormal{};
		for (int index = 0; index < 3; ++index) {
			const float localStart = core::Dot(offset, axes[index]);
			const float localDirection = core::Dot(direction, axes[index]);

			if (std::abs(localDirection) < core::NEARLY_EQUAL_TOLERANCE) {
				if (std::abs(localStart) > halfSizes[index]) return false;
				continue;
			}

			float nearDistance = (-halfSizes[index] - localStart) / localDirection;
			float farDistance = (halfSizes[index] - localStart) / localDirection;
			if (nearDistance > farDistance) std::swap(nearDistance, farDistance);

			if (nearDistance > enterDistance) {
				enterDistance = nearDistance;
				enterNormal = localDirection > 0.0f ? -axes[index] : axes[index];
			}
			exitDistance = std::min(exitDistance, farDistance);
		}

		// 入る距離が負なら、始点は箱の中か、箱を通り過ぎている
		if (enterDistance < 0.0f || enterDistance > exitDistance || enterDistance > maxDistance) return false;

		hit = RaycastHit{ enterDistance, start + direction * enterDistance, enterNormal };
		return true;
	}


	bool RaycastTriangle(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldTriangle& triangle, RaycastHit& hit)
	{
		// Möller–Trumbore。当たる位置を A + u × edgeAB + v × edgeAC と置き、u、v、距離を一度に解く
		const core::Vector3 edgeAB = triangle.pointB - triangle.pointA;
		const core::Vector3 edgeAC = triangle.pointC - triangle.pointA;
		const core::Vector3 directionCrossAC = core::Cross(direction, edgeAC);

		// determinantは、表の法線とレイの向きの内積の符号を裏返したもの。
		// 0以下なら、裏から撃ったか、面と平行か、三角形が潰れている。
		const float determinant = core::Dot(edgeAB, directionCrossAC);
		if (determinant <= 0.0f) return false;

		const core::Vector3 offset = start - triangle.pointA;
		const float u = core::Dot(offset, directionCrossAC) / determinant;
		if (u < 0.0f || u > 1.0f) return false;

		const core::Vector3 offsetCrossAB = core::Cross(offset, edgeAB);
		const float v = core::Dot(direction, offsetCrossAB) / determinant;
		if (v < 0.0f || u + v > 1.0f) return false;

		const float distance = core::Dot(edgeAC, offsetCrossAB) / determinant;
		if (distance < 0.0f || distance > maxDistance) return false;

		hit = RaycastHit{ distance, start + direction * distance, core::Normalize(core::Cross(edgeAB, edgeAC)) };
		return true;
	}
} // namespace fangEngine::physics
