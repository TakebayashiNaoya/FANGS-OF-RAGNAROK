/**
 * @file SeparatingAxis.h
 * @brief 凸な形どうしの重なりとスイープを、分離軸で解く
 * @details 調べる軸は、両方の面の法線と、辺どうしの外積。
 * どれか1本の軸で射影が離れていれば、2つは重ならない。
 */
#pragma once
#include <array>
#include <span>
#include "Core/Math/Vector.h"
#include "Physics/Collision/Sweep.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	// 頂点の数の上限(箱の8つ)
	constexpr int MAX_CONVEX_POINTS = 8;


	/**
	 * @brief 分離軸で調べる凸な形
	 * @details 配列は持たず、呼ぶ側の配列を指す。
	 */
	struct ConvexShape
	{
		std::span<const core::Vector3> points;
		std::span<const core::Vector3> faceNormals;
		std::span<const core::Vector3> edgeDirections;
	};


	/**
	 * @brief 箱をConvexShapeで渡すための、頂点と向きの置き場
	 * @details ToConvexShapeで作ったConvexShapeを使い終わるまで、これを残しておく。
	 */
	struct ConvexBox
	{
		std::array<core::Vector3, 8> corners{};
		std::array<core::Vector3, 3> axes{}; // 箱は面の法線と辺の向きが同じ3本

		ConvexShape ToConvexShape() const { return ConvexShape{ corners, axes, axes }; }
	};


	/**
	 * @brief 三角形をConvexShapeで渡すための、頂点と向きの置き場
	 * @details ToConvexShapeで作ったConvexShapeを使い終わるまで、これを残しておく。
	 */
	struct ConvexTriangle
	{
		std::array<core::Vector3, 3> points{};
		std::array<core::Vector3, 4> normals{}; // 面の法線と、面の中で3辺に垂直な向き
		std::array<core::Vector3, 3> edges{};

		ConvexShape ToConvexShape() const { return ConvexShape{ points, std::span(normals).first(1), edges }; }

		// 三角形どうしの重なりで使う。同じ平面の2枚は、面の中の向きでしか離れていると言えないため
		ConvexShape ToConvexShapeWithSideNormals() const { return ConvexShape{ points, normals, edges }; }
	};


	ConvexBox      MakeConvexBox(const WorldBox& box);
	ConvexTriangle MakeConvexTriangle(const WorldTriangle& triangle);

	// 表面がちょうど触れている配置も重なりとする
	bool OverlapConvex(const ConvexShape& shapeA, const ConvexShape& shapeB);

	/**
	 * @details 頂点はMAX_CONVEX_POINTS個まで。
	 * 当たりの決まりはSweep.hの関数と同じ。
	 * 同じ平面の三角形どうしは当てない。
	 */
	bool SweepConvex(const ConvexShape& moving, const core::Vector3& displacement, const ConvexShape& target, SweepHit& hit);
} // namespace fangEngine::physics
