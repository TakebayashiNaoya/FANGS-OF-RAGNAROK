/**
 * @file ClosestPoint.h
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
	struct ClosestPoints
	{
		core::Vector3 pointA{};
		core::Vector3 pointB{};
	};


	/**
	 * @details 長さ0の線分は点として扱い、segmentStartを返す。
	 */
	core::Vector3 ClosestPointOnSegment(const core::Vector3& point, const core::Vector3& segmentStart, const core::Vector3& segmentEnd);

	/**
	 * @details 点が箱の中にあれば、点をそのまま返す。
	 */
	core::Vector3 ClosestPointOnBox(const core::Vector3& point, const WorldBox& box);

	/**
	 * @details 平行に近い線分で答えが崩れないよう、中だけdoubleで計算する。
	 */
	ClosestPoints ClosestPointsSegmentSegment(const core::Vector3& startA, const core::Vector3& endA, const core::Vector3& startB, const core::Vector3& endB);

	/**
	 * @details 線分が箱を貫くか箱の中にあれば、箱に入る点を両方の点として返す(距離0)。
	 */
	ClosestPoints ClosestPointsSegmentBox(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldBox& box);
} // namespace fangEngine::physics
