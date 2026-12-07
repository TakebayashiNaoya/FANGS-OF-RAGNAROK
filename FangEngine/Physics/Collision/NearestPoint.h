/**
 * @file NearestPoint.h
 * @brief 2つの形のいちばん近い点を求める部品
 * @details 重なりとスイープの両方が使う。状態を持たず、世界の座標の形だけを受け取る。
 */
#pragma once
#include "Core/Math/Vector.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	/**
	 * @brief いちばん近い点の組
	 * @details pointAは1つ目の引数の形の上、pointBは2つ目の引数の形の上の点。
	 */
	struct NearestPoints
	{
		core::Vector3 pointA{};
		core::Vector3 pointB{};
	};


	core::Vector3 FindNearestPointOnSegment(const core::Vector3& point, const core::Vector3& segmentStart, const core::Vector3& segmentEnd);

	core::Vector3 FindNearestPointOnBox(const core::Vector3& point, const WorldBox& box);

	core::Vector3 FindNearestPointOnTriangle(const core::Vector3& point, const WorldTriangle& triangle);

	NearestPoints FindNearestPointsBetweenSegments(const core::Vector3& startA, const core::Vector3& endA, const core::Vector3& startB, const core::Vector3& endB);

	NearestPoints FindNearestPointsBetweenSegmentAndBox(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldBox& box);

	NearestPoints FindNearestPointsBetweenSegmentAndTriangle(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldTriangle& triangle);
} // namespace fangEngine::physics
