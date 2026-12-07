/**
 * @file ConservativeAdvancement.h
 * @brief Conservative Advancementで、動く形が相手に触れるまでに、移動のどれだけを進めるかを求める
 * @details 「今の隙間 ÷ 近づく速さ」だけ進めても、その間はぶつからない。
 * これを触れるまで繰り返すので、すり抜けない。
 * 芯が凸な形どうしでしか使えない。
 */
#pragma once
#include "Core/Math/Math.h"
#include "Core/Math/Vector.h"
#include "Physics/Collision/NearestPoint.h"
#include "Physics/Collision/Sweep.h"


namespace fangEngine::physics
{
	struct AdvanceResult
	{
		float         moveRatio = 1.0f;
		core::Vector3 normal{};         // 相手➡動く側の向き(長さ1)
		NearestPoints corePoints{};     // pointAが動く側
	};


	/**
	 * @param radiusSum 両方の半径の和。箱は半径0として足す
	 * @param nearestPointsAt NearestPoints(const core::Vector3& offset)。動く側をoffsetだけずらして、芯どうしの最近点を返す
	 */
	template <typename TFunction>
	bool AdvanceConservatively(const core::Vector3& displacement, float radiusSum, TFunction&& nearestPointsAt, AdvanceResult& result)
	{
		// 32回で触れないのは、かすめるように近づくときくらい。
		// すり抜けるよりはいいので、そのときも当たりにする。
		constexpr int MAX_ITERATIONS = 32;

		float moveRatio = 0.0f;
		for (int iteration = 0; iteration < MAX_ITERATIONS; ++iteration) {
			const NearestPoints corePoints = nearestPointsAt(displacement * moveRatio);
			const core::Vector3 separation = corePoints.pointA - corePoints.pointB;
			const float distance = core::Length(separation);

			// 芯どうしが重なると法線が決まらない。
			// 当たりにすると抜け出せなくなるので、外れにする。
			if (distance < core::NEARLY_EQUAL_TOLERANCE) return false;

			result = AdvanceResult{ moveRatio, separation / distance, corePoints };

			// 法線の向きに近づいていなければ、この先も当たらない。
			// 床に立って歩くときはここで抜ける。
			const float approachSpeed = -core::Dot(displacement, result.normal);
			if (approachSpeed <= 0.0f) return false;

			const float gap = distance - radiusSum;
			if (gap <= CONTACT_TOLERANCE) return true;

			moveRatio += gap / approachSpeed;
			if (moveRatio > 1.0f) return false;
		}
		return true;
	}
} // namespace fangEngine::physics
