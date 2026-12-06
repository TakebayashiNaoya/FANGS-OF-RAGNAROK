/**
 * @file CollisionDispatch.cpp
 * @brief 形の組で計算の関数を選ぶ入口の実装
 */
#include "CollisionDispatch.h"
#include "Core/Log.h"
#include "Physics/Overlap.h"
#include "Physics/WorldShape.h"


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
		const bool          isSwapped = b.id.shapeType < a.id.shapeType;
		const ColliderBase& first     = isSwapped ? b : a;
		const ColliderBase& second    = isSwapped ? a : b;

		// 入れ物は形ごとに分かれているため、shapeTypeが指す型へ戻せる
		switch (MakePairKey(first.id.shapeType, second.id.shapeType))
		{
		case MakePairKey(enShapeType_Sphere, enShapeType_Capsule):
			return OverlapSphereCapsule(ToWorld(static_cast<const SphereCollider&>(first)), ToWorld(static_cast<const CapsuleCollider&>(second)));
		case MakePairKey(enShapeType_Capsule, enShapeType_Capsule):
			return OverlapCapsuleCapsule(ToWorld(static_cast<const CapsuleCollider&>(first)), ToWorld(static_cast<const CapsuleCollider&>(second)));
		case MakePairKey(enShapeType_Capsule, enShapeType_Box):
			return OverlapCapsuleBox(ToWorld(static_cast<const CapsuleCollider&>(first)), ToWorld(static_cast<const BoxCollider&>(second)));
		default:
			core::LogError(L"この形の組の重なりは、まだ調べられません");
			return false;
		}
	}
} // namespace fangEngine::physics
