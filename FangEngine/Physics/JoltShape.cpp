/**
 * @file JoltShape.cpp
 * @brief Joltの形を作る関数の実装
 */
#include "JoltShape.h"
#include "Physics/PhysicsWorldImpl.h"
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>


namespace fangEngine::physics
{
	JPH::RefConst<JPH::Shape> CreateBoxShape(const core::Vector3& size)
	{
		// Joltの箱は中心から面までの長さで作るため、全幅を半分にする
		const JPH::BoxShapeSettings shape(ToJoltVector(size * 0.5f));
		// 参照の数が0になったときにdeleteされないよう、ローカル変数だと印を付ける
		shape.SetEmbedded();
		return shape.Create().Get();
	}


	JPH::RefConst<JPH::Shape> CreateCapsuleShapeAtFeet(float radius, float height)
	{
		// Joltのカプセルは中心が原点のため、全高の半分だけ上げる
		const JPH::RotatedTranslatedShapeSettings shape(
			JPH::Vec3(0.0f, height * 0.5f, 0.0f),
			JPH::Quat::sIdentity(),
			new JPH::CapsuleShape(height * 0.5f - radius, radius)
		);
		shape.SetEmbedded();
		return shape.Create().Get();
	}
} // namespace fangEngine::physics
