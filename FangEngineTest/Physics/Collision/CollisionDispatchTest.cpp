/**
 * @file CollisionDispatchTest.cpp
 * @brief 形の組で計算を選ぶ入口のテスト
 */
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Collision/CollisionDispatch.h"
#include "Physics/Shape/WorldShape.h"
#include "Physics/TestMesh.h"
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
			collider.position = position;
			collider.radius = 0.5f;
			return collider;
		}

		CapsuleCollider MakeCapsule(const core::Vector3& position)
		{
			CapsuleCollider collider;
			collider.id.shapeType = enShapeType_Capsule;
			collider.position = position;
			collider.radius = 0.5f;
			collider.halfSegmentLength = 0.5f;
			return collider;
		}

		BoxCollider MakeBox(const core::Vector3& position, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			BoxCollider collider;
			collider.id.shapeType = enShapeType_Box;
			collider.position = position;
			collider.rotation = rotation;
			collider.halfSize = core::Vector3::ONE;
			return collider;
		}

		// 1辺2mの箱の形
		MeshCollider MakeMesh(const core::Vector3& position, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			MeshCollider collider = MakeBoxMesh(position, core::Vector3::ONE, rotation);
			collider.id.shapeType = enShapeType_Mesh;
			return collider;
		}
	}


	TEST_CASE("重なりの入口: 引数の順を入れ替えても同じ答えになる")
	{
		const CapsuleCollider capsule = MakeCapsule(core::Vector3::ZERO);

		const SphereCollider nearSphere = MakeSphere(core::Vector3{ 0.999f, 0.0f, 0.0f });
		const SphereCollider farSphere = MakeSphere(core::Vector3{ 1.001f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearSphere, capsule));
		CHECK(OverlapColliders(capsule, nearSphere));
		CHECK_FALSE(OverlapColliders(farSphere, capsule));
		CHECK_FALSE(OverlapColliders(capsule, farSphere));

		const BoxCollider nearBox = MakeBox(core::Vector3{ 1.499f, 0.0f, 0.0f });
		const BoxCollider farBox = MakeBox(core::Vector3{ 1.501f, 0.0f, 0.0f });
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

		const SphereCollider sphere = MakeSphere(core::Vector3::ZERO);
		CHECK(OverlapColliders(sphere, MakeSphere(core::Vector3{ 0.999f, 0.0f, 0.0f })));
		CHECK_FALSE(OverlapColliders(sphere, MakeSphere(core::Vector3{ 1.001f, 0.0f, 0.0f })));

		const BoxCollider box = MakeBox(core::Vector3::ZERO);
		CHECK(OverlapColliders(box, MakeBox(core::Vector3{ 1.999f, 0.0f, 0.0f })));
		CHECK_FALSE(OverlapColliders(box, MakeBox(core::Vector3{ 2.001f, 0.0f, 0.0f })));
	}


	TEST_CASE("重なりの入口: 球と箱は、引数の順を入れ替えても同じ答えになる")
	{
		const BoxCollider box = MakeBox(core::Vector3::ZERO);
		const SphereCollider nearSphere = MakeSphere(core::Vector3{ 1.499f, 0.0f, 0.0f });
		const SphereCollider farSphere = MakeSphere(core::Vector3{ 1.501f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearSphere, box));
		CHECK(OverlapColliders(box, nearSphere));
		CHECK_FALSE(OverlapColliders(farSphere, box));
		CHECK_FALSE(OverlapColliders(box, farSphere));
	}


	TEST_CASE("重なりの入口: 球・カプセルとメッシュは、引数の順を入れ替えても同じ答えになる")
	{
		const MeshCollider mesh = MakeMesh(core::Vector3::ZERO);
		const SphereCollider nearSphere = MakeSphere(core::Vector3{ 1.499f, 0.0f, 0.0f });
		const SphereCollider farSphere = MakeSphere(core::Vector3{ 1.501f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearSphere, mesh));
		CHECK(OverlapColliders(mesh, nearSphere));
		CHECK_FALSE(OverlapColliders(farSphere, mesh));
		CHECK_FALSE(OverlapColliders(mesh, farSphere));

		const CapsuleCollider nearCapsule = MakeCapsule(core::Vector3{ 0.0f, 1.999f, 0.0f });
		const CapsuleCollider farCapsule = MakeCapsule(core::Vector3{ 0.0f, 2.001f, 0.0f });
		CHECK(OverlapColliders(nearCapsule, mesh));
		CHECK(OverlapColliders(mesh, nearCapsule));
		CHECK_FALSE(OverlapColliders(farCapsule, mesh));
		CHECK_FALSE(OverlapColliders(mesh, farCapsule));
	}


	TEST_CASE("重なりの入口: 箱とメッシュは引数の順を入れ替えても同じ答えになり、メッシュどうしも選べる")
	{
		const MeshCollider mesh = MakeMesh(core::Vector3::ZERO);
		const BoxCollider nearBox = MakeBox(core::Vector3{ 1.999f, 0.0f, 0.0f });
		const BoxCollider farBox = MakeBox(core::Vector3{ 2.001f, 0.0f, 0.0f });
		CHECK(OverlapColliders(nearBox, mesh));
		CHECK(OverlapColliders(mesh, nearBox));
		CHECK_FALSE(OverlapColliders(farBox, mesh));
		CHECK_FALSE(OverlapColliders(mesh, farBox));

		CHECK(OverlapColliders(MakeMesh(core::Vector3{ 1.999f, 0.0f, 0.0f }), mesh));
		CHECK_FALSE(OverlapColliders(MakeMesh(core::Vector3{ 2.001f, 0.0f, 0.0f }), mesh));
	}


	TEST_CASE("スイープの入口: 並べ替えのいらない組は、計算の関数を直接呼んだ答えと同じになる")
	{
		const SphereCollider sphere = MakeSphere(core::Vector3{ -3.0f, 0.0f, 0.0f });
		const CapsuleCollider capsule = MakeCapsule(core::Vector3::ZERO);
		const core::Vector3 displacement{ 4.0f, 1.0f, 0.0f };

		SweepHit throughDispatch;
		SweepHit direct;
		REQUIRE(SweepColliders(sphere, displacement, capsule, throughDispatch));
		REQUIRE(SweepSphereCapsule(ToWorld(sphere), displacement, ToWorld(capsule), direct));
		CHECK(throughDispatch.moveRatio == direct.moveRatio);
		CHECK(IsNear(throughDispatch.normal, direct.normal));
		CHECK(IsNear(throughDispatch.position, direct.position));

		const BoxCollider movingBox = MakeBox(core::Vector3{ -3.0f, 0.5f, 0.0f });
		const BoxCollider targetBox = MakeBox(core::Vector3::ZERO);
		REQUIRE(SweepColliders(movingBox, displacement, targetBox, throughDispatch));
		REQUIRE(SweepBoxBox(ToWorld(movingBox), displacement, ToWorld(targetBox), direct));
		CHECK(throughDispatch.moveRatio == direct.moveRatio);
		CHECK(IsNear(throughDispatch.normal, direct.normal));
		CHECK(IsNear(throughDispatch.position, direct.position));

		const MeshCollider mesh = MakeMesh(core::Vector3::ZERO);
		REQUIRE(SweepColliders(sphere, displacement, mesh, throughDispatch));
		REQUIRE(SweepSphereMesh(ToWorld(sphere), displacement, ToWorld(mesh), direct));
		CHECK(throughDispatch.moveRatio == direct.moveRatio);
		CHECK(IsNear(throughDispatch.normal, direct.normal));
		CHECK(IsNear(throughDispatch.position, direct.position));

		REQUIRE(SweepColliders(movingBox, displacement, mesh, throughDispatch));
		REQUIRE(SweepBoxMesh(ToWorld(movingBox), displacement, ToWorld(mesh), direct));
		CHECK(throughDispatch.moveRatio == direct.moveRatio);
		CHECK(IsNear(throughDispatch.normal, direct.normal));
		CHECK(IsNear(throughDispatch.position, direct.position));

		const MeshCollider movingMesh = MakeMesh(core::Vector3{ -3.0f, 0.5f, 0.0f });
		REQUIRE(SweepColliders(movingMesh, displacement, mesh, throughDispatch));
		REQUIRE(SweepMeshMesh(ToWorld(movingMesh), displacement, ToWorld(mesh), direct));
		CHECK(throughDispatch.moveRatio == direct.moveRatio);
		CHECK(IsNear(throughDispatch.normal, direct.normal));
		CHECK(IsNear(throughDispatch.position, direct.position));
	}


	TEST_CASE("スイープの入口: 動く側と相手を入れ替えると、進めた割合は同じ、法線は逆、接点は動いたぶんずれる")
	{
		// sweepAB: Aをdisplacementだけ動かす。sweepBA: Bを逆向きに動かす
		const auto checkSwapped = [](const ColliderBase& a, const ColliderBase& b, const core::Vector3& displacement) {
			SweepHit sweepAB;
			SweepHit sweepBA;
			REQUIRE(SweepColliders(a, displacement, b, sweepAB));
			REQUIRE(SweepColliders(b, -displacement, a, sweepBA));
			CHECK(sweepBA.moveRatio == doctest::Approx(sweepAB.moveRatio));
			CHECK(IsNear(sweepBA.normal, -sweepAB.normal));
			CHECK(IsNear(sweepAB.position, sweepBA.position + displacement * sweepAB.moveRatio, 1.0e-4f));
		};

		const CapsuleCollider capsule = MakeCapsule(core::Vector3::ZERO);
		checkSwapped(MakeSphere(core::Vector3{ -3.0f, 0.0f, 0.0f }), capsule, core::Vector3{ 4.0f, 1.0f, 0.0f });
		checkSwapped(MakeCapsule(core::Vector3{ 3.0f, 0.3f, 0.0f }), MakeBox(core::Vector3::ZERO), core::Vector3{ -2.0f, 0.0f, 0.2f });
		checkSwapped(MakeCapsule(core::Vector3{ 0.0f, 0.0f, 3.0f }), capsule, core::Vector3{ 0.5f, 0.0f, -3.0f });
		checkSwapped(MakeSphere(core::Vector3{ 0.0f, 3.0f, 0.0f }), MakeSphere(core::Vector3::ZERO), core::Vector3{ 0.3f, -4.0f, 0.0f });
		checkSwapped(MakeBox(core::Vector3::ZERO), MakeSphere(core::Vector3{ 0.5f, 0.0f, 3.0f }), core::Vector3{ 0.0f, 0.0f, 2.0f });
		checkSwapped(MakeSphere(core::Vector3{ 0.3f, 3.0f, 0.0f }), MakeMesh(core::Vector3::ZERO), core::Vector3{ 0.0f, -2.0f, 0.2f });
		checkSwapped(MakeMesh(core::Vector3::ZERO), MakeCapsule(core::Vector3{ 3.0f, 0.3f, 0.0f }), core::Vector3{ 2.0f, 0.0f, 0.2f });

		// メッシュの面どうしが触れると、三角形ごとに接点が違い、入れ替えると別の三角形の接点になる。
		// 縦の辺と横の辺が交わる1点で触れる配置にする。
		const core::Quaternion standing = core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(45.0f));
		const core::Quaternion lying = core::Quaternion::AngleAxis(core::Vector3::RIGHT, core::DegreesToRadians(45.0f));
		const core::Vector3 movingPosition{ 0.2f, 0.0f, 3.0f };
		const core::Vector3 targetPosition{ 0.0f, 0.3f, 0.0f };
		const core::Vector3 displacement{ 0.0f, 0.0f, -2.0f };
		checkSwapped(MakeBox(movingPosition, standing), MakeMesh(targetPosition, lying), displacement);
		checkSwapped(MakeMesh(movingPosition, standing), MakeBox(targetPosition, lying), displacement);
		checkSwapped(MakeMesh(movingPosition, standing), MakeMesh(targetPosition, lying), displacement);
	}
} // namespace fangEngine::test
