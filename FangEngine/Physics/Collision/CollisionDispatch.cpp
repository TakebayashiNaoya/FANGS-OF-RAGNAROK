/**
 * @file CollisionDispatch.cpp
 * @brief 形の組で計算の関数を選ぶ入口の実装
 */
#include "CollisionDispatch.h"
#include "Core/Log.h"
#include "Physics/Collision/Overlap.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	namespace
	{
		constexpr int MakePairKey(EnShapeType first, EnShapeType second)
		{
			return first * enShapeType_Num + second;
		}
	}


	bool OverlapColliders(const ColliderBase& a, const ColliderBase& b)
	{
		// 番号の小さい形を1つ目にそろえ、4×4の組を10本に減らす
		const bool isSwapped = b.id.shapeType < a.id.shapeType;
		const ColliderBase& first = isSwapped ? b : a;
		const ColliderBase& second = isSwapped ? a : b;

		// 入れ物は形ごとに分かれているため、shapeTypeが指す型へ戻せる
		switch (MakePairKey(first.id.shapeType, second.id.shapeType))
		{
		case MakePairKey(enShapeType_Sphere, enShapeType_Sphere):
			return OverlapSphereSphere(ToWorld(static_cast<const SphereCollider&>(first)), ToWorld(static_cast<const SphereCollider&>(second)));
		case MakePairKey(enShapeType_Sphere, enShapeType_Capsule):
			return OverlapSphereCapsule(ToWorld(static_cast<const SphereCollider&>(first)), ToWorld(static_cast<const CapsuleCollider&>(second)));
		case MakePairKey(enShapeType_Sphere, enShapeType_Box):
			return OverlapSphereBox(ToWorld(static_cast<const SphereCollider&>(first)), ToWorld(static_cast<const BoxCollider&>(second)));
		case MakePairKey(enShapeType_Sphere, enShapeType_Mesh):
			return OverlapSphereMesh(ToWorld(static_cast<const SphereCollider&>(first)), ToWorld(static_cast<const MeshCollider&>(second)));
		case MakePairKey(enShapeType_Capsule, enShapeType_Capsule):
			return OverlapCapsuleCapsule(ToWorld(static_cast<const CapsuleCollider&>(first)), ToWorld(static_cast<const CapsuleCollider&>(second)));
		case MakePairKey(enShapeType_Capsule, enShapeType_Box):
			return OverlapCapsuleBox(ToWorld(static_cast<const CapsuleCollider&>(first)), ToWorld(static_cast<const BoxCollider&>(second)));
		case MakePairKey(enShapeType_Capsule, enShapeType_Mesh):
			return OverlapCapsuleMesh(ToWorld(static_cast<const CapsuleCollider&>(first)), ToWorld(static_cast<const MeshCollider&>(second)));
		case MakePairKey(enShapeType_Box, enShapeType_Box):
			return OverlapBoxBox(ToWorld(static_cast<const BoxCollider&>(first)), ToWorld(static_cast<const BoxCollider&>(second)));
		case MakePairKey(enShapeType_Box, enShapeType_Mesh):
			return OverlapBoxMesh(ToWorld(static_cast<const BoxCollider&>(first)), ToWorld(static_cast<const MeshCollider&>(second)));
		case MakePairKey(enShapeType_Mesh, enShapeType_Mesh):
			return OverlapMeshMesh(ToWorld(static_cast<const MeshCollider&>(first)), ToWorld(static_cast<const MeshCollider&>(second)));
		default:
			core::LogError(L"形の種類が正しくありません");
			return false;
		}
	}


	bool SweepColliders(const ColliderBase& moving, const core::Vector3& displacement, const ColliderBase& target, SweepHit& hit)
	{
		// Sweepの関数は番号の小さい形を動く側に取るので、逆なら入れ替えて解く
		const bool isSwapped = target.id.shapeType < moving.id.shapeType;
		const ColliderBase& first = isSwapped ? target : moving;
		const ColliderBase& second = isSwapped ? moving : target;
		const core::Vector3 firstDisplacement = isSwapped ? -displacement : displacement;

		bool isHit = false;
		switch (MakePairKey(first.id.shapeType, second.id.shapeType))
		{
		case MakePairKey(enShapeType_Sphere, enShapeType_Sphere):
			isHit = SweepSphereSphere(ToWorld(static_cast<const SphereCollider&>(first)), firstDisplacement, ToWorld(static_cast<const SphereCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Sphere, enShapeType_Capsule):
			isHit = SweepSphereCapsule(ToWorld(static_cast<const SphereCollider&>(first)), firstDisplacement, ToWorld(static_cast<const CapsuleCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Sphere, enShapeType_Box):
			isHit = SweepSphereBox(ToWorld(static_cast<const SphereCollider&>(first)), firstDisplacement, ToWorld(static_cast<const BoxCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Sphere, enShapeType_Mesh):
			isHit = SweepSphereMesh(ToWorld(static_cast<const SphereCollider&>(first)), firstDisplacement, ToWorld(static_cast<const MeshCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Capsule, enShapeType_Capsule):
			isHit = SweepCapsuleCapsule(ToWorld(static_cast<const CapsuleCollider&>(first)), firstDisplacement, ToWorld(static_cast<const CapsuleCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Capsule, enShapeType_Box):
			isHit = SweepCapsuleBox(ToWorld(static_cast<const CapsuleCollider&>(first)), firstDisplacement, ToWorld(static_cast<const BoxCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Capsule, enShapeType_Mesh):
			isHit = SweepCapsuleMesh(ToWorld(static_cast<const CapsuleCollider&>(first)), firstDisplacement, ToWorld(static_cast<const MeshCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Box, enShapeType_Box):
			isHit = SweepBoxBox(ToWorld(static_cast<const BoxCollider&>(first)), firstDisplacement, ToWorld(static_cast<const BoxCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Box, enShapeType_Mesh):
			isHit = SweepBoxMesh(ToWorld(static_cast<const BoxCollider&>(first)), firstDisplacement, ToWorld(static_cast<const MeshCollider&>(second)), hit);
			break;
		case MakePairKey(enShapeType_Mesh, enShapeType_Mesh):
			isHit = SweepMeshMesh(ToWorld(static_cast<const MeshCollider&>(first)), firstDisplacement, ToWorld(static_cast<const MeshCollider&>(second)), hit);
			break;
		default:
			core::LogError(L"形の種類が正しくありません");
			return false;
		}

		// 入れ替えて解いた答えは「相手が逆に動いた」ときのもの。
		// 法線を裏返し、接点は動いたぶんずらして戻す。
		if (isHit && isSwapped) {
			hit.normal = -hit.normal;
			hit.position += displacement * hit.moveRatio;
		}
		return isHit;
	}
} // namespace fangEngine::physics
