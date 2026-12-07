/**
 * @file RaycastTest.cpp
 * @brief レイキャストの4本のテスト
 * @details 手で計算した距離・位置・法線と比べる。
 */
#include <cmath>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Collision/Raycast.h"
#include "Physics/Shape/Collider.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		constexpr float DISTANCE_TOLERANCE = 1.0e-4f;
		constexpr float ONE_MILLIMETER     = 1.0e-3f;

		// 半径0.5m、全高2mのカプセル。芯はy = −0.5から0.5
		WorldCapsule MakeCapsule()
		{
			CapsuleCollider collider;
			collider.radius = 0.5f;
			collider.halfSegmentLength = 0.5f;
			return ToWorld(collider);
		}

		// 1辺2mの箱
		WorldBox MakeBox(const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			BoxCollider collider;
			collider.rotation = rotation;
			collider.halfSize = core::Vector3::ONE;
			return ToWorld(collider);
		}

		// x = 5に立てた、表が−Xを向く三角形
		constexpr WorldTriangle TRIANGLE{
			core::Vector3{ 5.0f, -2.0f, -2.0f },
			core::Vector3{ 5.0f, 0.0f, 3.0f },
			core::Vector3{ 5.0f, 2.0f, -2.0f },
		};
	}


	TEST_CASE("RaycastSphere: 中心へ撃つと手前の面に、ずらして撃つと斜めの面に当たる")
	{
		const WorldSphere sphere{ core::Vector3::ZERO, 1.0f };

		RaycastHit hit;
		REQUIRE(RaycastSphere(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3::RIGHT, 10.0f, sphere, hit));
		CHECK(hit.distance == doctest::Approx(4.0f).epsilon(DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.position, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));

		// y = 0.6の高さでは、球の面はx = −0.8
		REQUIRE(RaycastSphere(core::Vector3{ -5.0f, 0.6f, 0.0f }, core::Vector3::RIGHT, 10.0f, sphere, hit));
		CHECK(hit.distance == doctest::Approx(4.2f).epsilon(DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.position, core::Vector3{ -0.8f, 0.6f, 0.0f }));
		CHECK(IsNear(hit.normal, core::Vector3{ -0.8f, 0.6f, 0.0f }));

		CHECK(RaycastSphere(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3::RIGHT, 4.0f, sphere, hit));
		CHECK_FALSE(RaycastSphere(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3::RIGHT, 4.0f - ONE_MILLIMETER, sphere, hit));
		CHECK_FALSE(RaycastSphere(core::Vector3{ 0.0f, 0.5f, 0.0f }, core::Vector3::RIGHT, 10.0f, sphere, hit));
		CHECK_FALSE(RaycastSphere(core::Vector3{ -5.0f, 0.0f, 0.0f }, -core::Vector3::RIGHT, 10.0f, sphere, hit));
	}


	TEST_CASE("RaycastCapsule: 側面と、両端の球のどちらにも当たる")
	{
		const WorldCapsule capsule = MakeCapsule();

		RaycastHit hit;
		SUBCASE("側面")
		{
			REQUIRE(RaycastCapsule(core::Vector3{ -5.0f, 0.2f, 0.0f }, core::Vector3::RIGHT, 10.0f, capsule, hit));
			CHECK(hit.distance == doctest::Approx(4.5f).epsilon(DISTANCE_TOLERANCE));
			CHECK(IsNear(hit.position, core::Vector3{ -0.5f, 0.2f, 0.0f }));
			CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));

			CHECK(RaycastCapsule(core::Vector3{ -5.0f, 0.2f, 0.0f }, core::Vector3::RIGHT, 4.5f, capsule, hit));
			CHECK_FALSE(RaycastCapsule(core::Vector3{ -5.0f, 0.2f, 0.0f }, core::Vector3::RIGHT, 4.5f - ONE_MILLIMETER, capsule, hit));
		}
		SUBCASE("上の端の球を真上から")
		{
			REQUIRE(RaycastCapsule(core::Vector3{ 0.0f, 5.0f, 0.0f }, -core::Vector3::UP, 10.0f, capsule, hit));
			CHECK(hit.distance == doctest::Approx(4.0f).epsilon(DISTANCE_TOLERANCE));
			CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }));
			CHECK(IsNear(hit.normal, core::Vector3::UP));
		}
		SUBCASE("上の端の球を横から。y = 0.8は芯の端より0.3上なので、球の面はx = -0.4")
		{
			REQUIRE(RaycastCapsule(core::Vector3{ -5.0f, 0.8f, 0.0f }, core::Vector3::RIGHT, 10.0f, capsule, hit));
			CHECK(hit.distance == doctest::Approx(4.6f).epsilon(DISTANCE_TOLERANCE));
			CHECK(IsNear(hit.position, core::Vector3{ -0.4f, 0.8f, 0.0f }));
			CHECK(IsNear(hit.normal, core::Vector3{ -0.8f, 0.6f, 0.0f }));
		}
		SUBCASE("始点が中なら、下へ撃っても反対の端の球に当たらない")
		{
			CHECK_FALSE(RaycastCapsule(core::Vector3{ 0.0f, 0.7f, 0.0f }, -core::Vector3::UP, 10.0f, capsule, hit));
			CHECK_FALSE(RaycastCapsule(core::Vector3::ZERO, -core::Vector3::UP, 10.0f, capsule, hit));
		}
	}


	TEST_CASE("RaycastBox: 45度回した箱の斜めの面に当たる")
	{
		// 上から見ると|x| + |z| ≤ √2のひし形。z = 0.5では左の面がx = −(√2 − 0.5)
		const WorldBox box = MakeBox(core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(45.0f)));
		const core::Vector3 start{ -5.0f, 0.0f, 0.5f };
		const float expectedDistance = 5.0f - (std::sqrt(2.0f) - 0.5f);

		RaycastHit hit;
		REQUIRE(RaycastBox(start, core::Vector3::RIGHT, 10.0f, box, hit));
		CHECK(hit.distance == doctest::Approx(expectedDistance).epsilon(DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.position, start + core::Vector3::RIGHT * expectedDistance, DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Normalize(core::Vector3{ -1.0f, 0.0f, 1.0f }), DISTANCE_TOLERANCE));

		CHECK(RaycastBox(start, core::Vector3::RIGHT, expectedDistance + DISTANCE_TOLERANCE, box, hit));
		CHECK_FALSE(RaycastBox(start, core::Vector3::RIGHT, expectedDistance - ONE_MILLIMETER, box, hit));
		CHECK_FALSE(RaycastBox(core::Vector3{ 0.5f, 0.0f, 0.0f }, core::Vector3::RIGHT, 10.0f, box, hit));
	}


	TEST_CASE("RaycastBox: 面と平行なレイは、面の外を通れば当たらない")
	{
		const WorldBox box = MakeBox();

		RaycastHit hit;
		CHECK_FALSE(RaycastBox(core::Vector3{ -5.0f, 1.5f, 0.0f }, core::Vector3::RIGHT, 10.0f, box, hit));

		REQUIRE(RaycastBox(core::Vector3{ -5.0f, 0.5f, 0.0f }, core::Vector3::RIGHT, 10.0f, box, hit));
		CHECK(hit.distance == doctest::Approx(4.0f).epsilon(DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("RaycastTriangle: 表から撃つと当たり、裏や平行からは当たらない")
	{
		RaycastHit hit;
		REQUIRE(RaycastTriangle(core::Vector3{ 0.0f, 0.5f, 0.5f }, core::Vector3::RIGHT, 10.0f, TRIANGLE, hit));
		CHECK(hit.distance == doctest::Approx(5.0f).epsilon(DISTANCE_TOLERANCE));
		CHECK(IsNear(hit.position, core::Vector3{ 5.0f, 0.5f, 0.5f }));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));

		CHECK(RaycastTriangle(core::Vector3::ZERO, core::Vector3::RIGHT, 5.0f, TRIANGLE, hit));
		CHECK_FALSE(RaycastTriangle(core::Vector3::ZERO, core::Vector3::RIGHT, 5.0f - ONE_MILLIMETER, TRIANGLE, hit));

		// z = 0.5では三角形はy = −1から1までなので、y = 1.5は外れる
		CHECK_FALSE(RaycastTriangle(core::Vector3{ 0.0f, 1.5f, 0.5f }, core::Vector3::RIGHT, 10.0f, TRIANGLE, hit));
		CHECK_FALSE(RaycastTriangle(core::Vector3{ 10.0f, 0.0f, 0.0f }, -core::Vector3::RIGHT, 10.0f, TRIANGLE, hit));
		CHECK_FALSE(RaycastTriangle(core::Vector3{ 4.0f, -5.0f, 0.0f }, core::Vector3::UP, 10.0f, TRIANGLE, hit));
		CHECK_FALSE(RaycastTriangle(core::Vector3{ 5.0f, -5.0f, 0.0f }, core::Vector3::UP, 10.0f, TRIANGLE, hit));
	}
} // namespace fangEngine::test
