/**
 * @file Overlap.h
 * @brief 2つの形が重なっているかを調べる関数
 * @details 関数名と引数は、EnShapeTypeの番号が小さい形を先に置く。
 * 表面がちょうど触れている配置も重なりとする。
 * メッシュは面だけなので、閉じたメッシュの中に入りきった形とは重ならない。
 */
#pragma once
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	bool OverlapSphereSphere(const WorldSphere& sphereA, const WorldSphere& sphereB);
	bool OverlapSphereCapsule(const WorldSphere& sphere, const WorldCapsule& capsule);
	bool OverlapSphereBox(const WorldSphere& sphere, const WorldBox& box);
	bool OverlapSphereMesh(const WorldSphere& sphere, const WorldMesh& mesh);
	bool OverlapCapsuleCapsule(const WorldCapsule& capsuleA, const WorldCapsule& capsuleB);
	bool OverlapCapsuleBox(const WorldCapsule& capsule, const WorldBox& box);
	bool OverlapCapsuleMesh(const WorldCapsule& capsule, const WorldMesh& mesh);
	bool OverlapBoxBox(const WorldBox& boxA, const WorldBox& boxB);
	bool OverlapBoxMesh(const WorldBox& box, const WorldMesh& mesh);
	bool OverlapMeshMesh(const WorldMesh& meshA, const WorldMesh& meshB);
} // namespace fangEngine::physics
