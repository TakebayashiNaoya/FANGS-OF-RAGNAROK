/**
 * @file Sweep.h
 * @brief 動く形が相手に最初に触れるまでに、移動のどれだけを進めるかを求める
 * @details 名前と引数はEnShapeTypeの番号順。1つ目が動く側。
 */
#pragma once
#include "Core/Math/Vector.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	// 止まった位置に残る隙間の上限(m)
	constexpr float CONTACT_TOLERANCE = 1.0e-4f;


	struct SweepHit
	{
		float         moveRatio = 1.0f; // displacementのうち進めた割合(0〜1)
		core::Vector3 position{};       // 接点
		core::Vector3 normal{};         // 相手 ➡ 動く側の向き(長さ1)
	};


	/**
	 * @details 近づくときだけ当たりにする。
	 * 最初から重なっていればmoveRatioは0。
	 */
	bool SweepSphereSphere(const WorldSphere& moving, const core::Vector3& displacement, const WorldSphere& target, SweepHit& hit);
	bool SweepSphereCapsule(const WorldSphere& moving, const core::Vector3& displacement, const WorldCapsule& target, SweepHit& hit);
	bool SweepSphereBox(const WorldSphere& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit);
	bool SweepCapsuleCapsule(const WorldCapsule& moving, const core::Vector3& displacement, const WorldCapsule& target, SweepHit& hit);
	bool SweepCapsuleBox(const WorldCapsule& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit);
	bool SweepBoxBox(const WorldBox& moving, const core::Vector3& displacement, const WorldBox& target, SweepHit& hit);
} // namespace fangEngine::physics
