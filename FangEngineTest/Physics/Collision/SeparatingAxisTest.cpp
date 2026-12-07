/**
 * @file SeparatingAxisTest.cpp
 * @brief 分離軸の接点のテスト
 * @details 箱どうしの答えはSweepTestで見る。
 * ここでは三角形をConvexShapeで直接渡し、箱だけでは作れない触れ方の接点を見る。
 */
#include "Physics/Collision/SeparatingAxis.h"
#include "Physics/Shape/Collider.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		ConvexTriangle MakeTriangle(const core::Vector3& a, const core::Vector3& b, const core::Vector3& c)
		{
			return MakeConvexTriangle(WorldTriangle{ a, b, c });
		}
	}


	TEST_CASE("接点: 箱の底の面が三角形の辺に落ちると、面で切り抜いた辺の中点")
	{
		// 面の多角形を辺で切ると、辺の両端で切れずに面の重心へずれる
		const ConvexTriangle triangle = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.5f, -1.0f, 0.0f });
		BoxCollider collider;
		collider.position = core::Vector3{ 3.0f, 2.0f, 0.0f };
		collider.halfSize = core::Vector3{ 5.0f, 1.0f, 5.0f };
		const ConvexBox box = MakeConvexBox(ToWorld(collider));
		SweepHit hit;

		REQUIRE(SweepConvex(box.ToConvexShape(), core::Vector3{ 0.0f, -2.0f, 0.0f }, triangle.ToConvexShape(), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.5f, 0.0f, 0.0f }));
	}


	TEST_CASE("接点: 頂点どうしが触れると、その頂点")
	{
		// 辺の外積の軸で当たっても、その2辺が触れているとは限らない
		const ConvexTriangle moving = MakeTriangle(core::Vector3{ -1.0f, 0.0f, 4.0f }, core::Vector3{ 1.0f, 0.0f, 4.0f }, core::Vector3{ 0.0f, 0.0f, 2.0f });
		const ConvexTriangle target = MakeTriangle(core::Vector3{ 0.0f, -1.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f }, core::Vector3{ 0.0f, 0.0f, 1.0f });
		SweepHit hit;

		REQUIRE(SweepConvex(moving.ToConvexShape(), core::Vector3{ 0.0f, 0.0f, -2.0f }, target.ToConvexShape(), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 0.0f, 1.0f }));
	}


	TEST_CASE("重なり: 三角形の面を貫く箱は当たり、1mm離すと当たらない")
	{
		const ConvexTriangle triangle = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f });
		BoxCollider collider;
		collider.halfSize = core::Vector3{ 0.1f, 0.1f, 0.1f };

		collider.position = core::Vector3{ 0.2f, 0.2f, 0.0f };
		CHECK(OverlapConvex(MakeConvexBox(ToWorld(collider)).ToConvexShape(), triangle.ToConvexShape()));
		collider.position = core::Vector3{ 0.2f, 0.2f, 0.101f };
		CHECK_FALSE(OverlapConvex(MakeConvexBox(ToWorld(collider)).ToConvexShape(), triangle.ToConvexShape()));
	}


	TEST_CASE("重なり: 同じ平面の三角形は、面の中で重なれば当たり、離れると当たらない")
	{
		// 面の法線と辺の外積はどれも面に垂直なので、面の中の辺の法線がないと離れていると言えない
		const ConvexTriangle triangle = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f });
		const ConvexTriangle overlapping = MakeTriangle(core::Vector3{ 0.499f, 0.499f, 0.0f }, core::Vector3{ 1.5f, 0.5f, 0.0f }, core::Vector3{ 0.5f, 1.5f, 0.0f });
		const ConvexTriangle separated = MakeTriangle(core::Vector3{ 0.501f, 0.501f, 0.0f }, core::Vector3{ 1.5f, 0.5f, 0.0f }, core::Vector3{ 0.5f, 1.5f, 0.0f });
		CHECK(OverlapConvex(triangle.ToConvexShapeWithSideNormals(), overlapping.ToConvexShapeWithSideNormals()));
		CHECK_FALSE(OverlapConvex(triangle.ToConvexShapeWithSideNormals(), separated.ToConvexShapeWithSideNormals()));
	}


	TEST_CASE("スイープ: 同じ平面の三角形は、面の中でぶつかる向きに滑らせても当たらない。1mm上を通っても当たらない")
	{
		const ConvexTriangle moving = MakeTriangle(core::Vector3{ -2.0f, 0.0f, 0.0f }, core::Vector3{ -1.0f, 0.0f, 0.0f }, core::Vector3{ -2.0f, 1.0f, 0.0f });
		const ConvexTriangle target = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f });
		SweepHit hit;
		CHECK_FALSE(SweepConvex(moving.ToConvexShapeWithSideNormals(), core::Vector3{ 2.0f, 0.0f, 0.0f }, target.ToConvexShapeWithSideNormals(), hit));

		const ConvexTriangle above = MakeTriangle(core::Vector3{ -2.0f, 0.0f, 0.001f }, core::Vector3{ -1.0f, 0.0f, 0.001f }, core::Vector3{ -2.0f, 1.0f, 0.001f });
		CHECK_FALSE(SweepConvex(above.ToConvexShape(), core::Vector3{ 2.0f, 0.0f, 0.0f }, target.ToConvexShape(), hit));
	}
} // namespace fangEngine::test
