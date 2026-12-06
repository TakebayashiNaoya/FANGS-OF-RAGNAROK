/**
 * @file CollisionDispatchTest.cpp
 * @brief 形の組で計算を選ぶ入口のテスト
 * @details まだ計算のない組はLogErrorを通るため、ここでは呼ばない。
 */
#include "Physics/CollisionDispatch.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		SphereCollider MakeSphere(const core::Vector3& position)
		{
			SphereCollider collider;
			collider.id.shapeType = enShapeType_Sphere;
			collider.position     = position;
			collider.radius       = 0.5f;
			return collider;
		}

		CapsuleCollider MakeCapsule(const core::Vector3& position)
		{
			CapsuleCollider collider;
			collider.id.shapeType      = enShapeType_Capsule;
			collider.position          = position;
			collider.radius            = 0.5f;
			collider.halfSegmentLength = 0.5f;
			return collider;
		}

		BoxCollider MakeBox(const core::Vector3& position)
		{
			BoxCollider collider;
			collider.id.shapeType = enShapeType_Box;
			collider.position     = position;
			collider.halfSize     = core::Vector3::ONE;
			return collider;
		}
	}


	TEST_CASE("重なりの入口: 引数の順を入れ替えても同じ答えになる")
	{
		const CapsuleCollider capsule = MakeCapsule(core::Vector3::ZERO);

		const SphereCollider nearSphere = MakeSphere(core::Vector3{ 0.999f, 0.0f, 0.0f });
		const SphereCollider farSphere  = MakeSphere(core::Vector3{ 1.001f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearSphere, capsule));
		CHECK(OverlapColliders(capsule, nearSphere));
		CHECK_FALSE(OverlapColliders(farSphere, capsule));
		CHECK_FALSE(OverlapColliders(capsule, farSphere));

		const BoxCollider nearBox = MakeBox(core::Vector3{ 1.499f, 0.0f, 0.0f });
		const BoxCollider farBox  = MakeBox(core::Vector3{ 1.501f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearBox, capsule));
		CHECK(OverlapColliders(capsule, nearBox));
		CHECK_FALSE(OverlapColliders(farBox, capsule));
		CHECK_FALSE(OverlapColliders(capsule, farBox));
	}


	TEST_CASE("重なりの入口: 同じ形どうしの組も選べる")
	{
		const CapsuleCollider capsule = MakeCapsule(core::Vector3::ZERO);
		CHECK(OverlapColliders(capsule, MakeCapsule(core::Vector3{ 0.999f, 0.0f, 0.0f })));
		CHECK_FALSE(OverlapColliders(capsule, MakeCapsule(core::Vector3{ 1.001f, 0.0f, 0.0f })));
	}
} // namespace fangEngine::test
