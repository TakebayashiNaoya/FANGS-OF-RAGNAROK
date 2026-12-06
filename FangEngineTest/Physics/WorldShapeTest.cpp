/**
 * @file WorldShapeTest.cpp
 * @brief 世界の座標の形に直す処理のテスト
 */
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/WorldShape.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;


	TEST_CASE("球: 位置と倍率が掛かり、負の倍率でも半径は正になる")
	{
		SphereCollider collider;
		collider.position = core::Vector3{ 1.0f, 2.0f, 3.0f };
		collider.radius   = 0.5f;
		collider.scale    = 2.0f;

		const WorldSphere sphere = ToWorld(collider);
		CHECK(IsNear(sphere.center, core::Vector3{ 1.0f, 2.0f, 3.0f }));
		CHECK(sphere.radius == doctest::Approx(1.0f));

		collider.scale = -2.0f;
		CHECK(ToWorld(collider).radius == doctest::Approx(1.0f));
	}


	TEST_CASE("カプセル: Z軸で90度回すと、芯の線分がX軸に沿い、倍率で長さと半径が伸びる")
	{
		CapsuleCollider collider;
		collider.position          = core::Vector3{ 1.0f, 0.0f, 0.0f };
		collider.rotation          = core::Quaternion::AngleAxis(core::Vector3{ 0.0f, 0.0f, 1.0f }, core::DegreesToRadians(90.0f));
		collider.radius            = 0.5f;
		collider.halfSegmentLength = 0.5f;
		collider.scale             = 2.0f;

		// ローカルの+Yは、Z軸で90度回すと−Xを向く
		const WorldCapsule capsule = ToWorld(collider);
		CHECK(IsNear(capsule.pointA, core::Vector3{ 2.0f, 0.0f, 0.0f }));
		CHECK(IsNear(capsule.pointB, core::Vector3{ 0.0f, 0.0f, 0.0f }));
		CHECK(capsule.radius == doctest::Approx(1.0f));
	}


	TEST_CASE("箱: Y軸で90度回すと軸が回り、倍率は軸ごとに掛かる")
	{
		BoxCollider collider;
		collider.position = core::Vector3{ 0.0f, 1.0f, 0.0f };
		collider.rotation = core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(90.0f));
		collider.halfSize = core::Vector3{ 1.0f, 2.0f, 3.0f };
		collider.scale    = core::Vector3{ 2.0f, 1.0f, 0.5f };

		const WorldBox box = ToWorld(collider);
		CHECK(IsNear(box.center, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(box.axisX, core::Vector3{ 0.0f, 0.0f, -1.0f }));
		CHECK(IsNear(box.axisY, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(box.axisZ, core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(box.halfSize, core::Vector3{ 2.0f, 2.0f, 1.5f }));
	}


	TEST_CASE("範囲: 球とカプセルは半径ぶん広がる")
	{
		const Bounds sphereBounds = ComputeBounds(WorldSphere{ core::Vector3{ 1.0f, 2.0f, 3.0f }, 0.5f });
		CHECK(IsNear(sphereBounds.minimum, core::Vector3{ 0.5f, 1.5f, 2.5f }));
		CHECK(IsNear(sphereBounds.maximum, core::Vector3{ 1.5f, 2.5f, 3.5f }));

		const Bounds capsuleBounds = ComputeBounds(WorldCapsule{ core::Vector3{ 2.0f, 0.0f, 0.0f }, core::Vector3::ZERO, 1.0f });
		CHECK(IsNear(capsuleBounds.minimum, core::Vector3{ -1.0f, -1.0f, -1.0f }));
		CHECK(IsNear(capsuleBounds.maximum, core::Vector3{ 3.0f, 1.0f, 1.0f }));
	}


	TEST_CASE("範囲: 45度回した箱は、角まで包む")
	{
		BoxCollider collider;
		collider.rotation = core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(45.0f));
		collider.halfSize = core::Vector3::ONE;

		const Bounds  bounds   = ComputeBounds(ToWorld(collider));
		const float   diagonal = std::sqrt(2.0f);
		CHECK(IsNear(bounds.minimum, core::Vector3{ -diagonal, -1.0f, -diagonal }));
		CHECK(IsNear(bounds.maximum, core::Vector3{ diagonal, 1.0f, diagonal }));
	}


	TEST_CASE("範囲: 合わせると両方を包み、面が触れているだけでも交わる")
	{
		const Bounds left{ core::Vector3{ -2.0f, 0.0f, 0.0f }, core::Vector3{ -1.0f, 1.0f, 1.0f } };
		const Bounds right{ core::Vector3{ 1.0f, -1.0f, 0.0f }, core::Vector3{ 2.0f, 0.5f, 1.0f } };

		const Bounds merged = Merge(left, right);
		CHECK(IsNear(merged.minimum, core::Vector3{ -2.0f, -1.0f, 0.0f }));
		CHECK(IsNear(merged.maximum, core::Vector3{ 2.0f, 1.0f, 1.0f }));

		const Bounds touching{ core::Vector3{ -1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 1.0f } };
		CHECK(Intersects(left, touching));
		CHECK_FALSE(Intersects(left, right));
	}
} // namespace fangEngine::test
