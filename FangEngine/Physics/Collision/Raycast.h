/**
 * @file Raycast.h
 * @brief 半直線が形に最初に当たる位置を求める
 * @details directionは長さ1。
 * 始点が形の中なら、その形には当たらない。
 * maxDistanceちょうどの位置は当たりにする。
 */
#pragma once
#include "Core/Math/Vector.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	struct RaycastHit
	{
		float         distance = 0.0f; // 始点から当たった位置まで(m)
		core::Vector3 position{};
		core::Vector3 normal{};        // 当たった面 ➡ 始点の側の向き(長さ1)
	};


	bool RaycastSphere(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldSphere& sphere, RaycastHit& hit);
	bool RaycastCapsule(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldCapsule& capsule, RaycastHit& hit);
	bool RaycastBox(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldBox& box, RaycastHit& hit);

	/**
	 * @details 表の面だけに当てる。表は、頂点が時計回りに見える側(DirectXの表と同じ)。
	 */
	bool RaycastTriangle(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const WorldTriangle& triangle, RaycastHit& hit);
} // namespace fangEngine::physics
