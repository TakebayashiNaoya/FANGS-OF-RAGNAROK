/**
 * @file SeparatingAxisTest.cpp
 * @brief 分離軸の接点のテスト
 * @details 箱どうしの答えはSweepTestで見る。
 * ここでは三角形をConvexShapeで直接渡し、箱だけでは作れない触れ方の接点を見る。
 */
#include <array>
#include "Physics/Collision/SeparatingAxis.h"
#include "Physics/Shape/Collider.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		// 三角形の頂点と、法線・辺の向きの置き場
		struct Triangle
		{
			std::array<core::Vector3, 3> points{};
			std::array<core::Vector3, 1> normal{};
			std::array<core::Vector3, 3> edges{};

			ConvexShape ToConvexShape() const { return ConvexShape{ points, normal, edges }; }
		};

		Triangle MakeTriangle(const core::Vector3& a, const core::Vector3& b, const core::Vector3& c)
		{
			Triangle triangle;
			triangle.points = { a, b, c };
			triangle.normal = { core::Normalize(core::Cross(b - a, c - a)) };
			triangle.edges = { b - a, c - b, a - c };
			return triangle;
		}
	}


	TEST_CASE("接点: 箱の底の面が三角形の辺に落ちると、面で切り抜いた辺の中点")
	{
		// 面の多角形を辺で切ると、辺の両端で切れずに面の重心へずれる
		const Triangle triangle = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.5f, -1.0f, 0.0f });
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
		const Triangle moving = MakeTriangle(core::Vector3{ -1.0f, 0.0f, 4.0f }, core::Vector3{ 1.0f, 0.0f, 4.0f }, core::Vector3{ 0.0f, 0.0f, 2.0f });
		const Triangle target = MakeTriangle(core::Vector3{ 0.0f, -1.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f }, core::Vector3{ 0.0f, 0.0f, 1.0f });
		SweepHit hit;

		REQUIRE(SweepConvex(moving.ToConvexShape(), core::Vector3{ 0.0f, 0.0f, -2.0f }, target.ToConvexShape(), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 0.0f, 1.0f }));
	}


	TEST_CASE("重なり: 三角形の面を貫く箱は当たり、1mm離すと当たらない")
	{
		const Triangle triangle = MakeTriangle(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f });
		BoxCollider collider;
		collider.halfSize = core::Vector3{ 0.1f, 0.1f, 0.1f };

		collider.position = core::Vector3{ 0.2f, 0.2f, 0.0f };
		CHECK(OverlapConvex(MakeConvexBox(ToWorld(collider)).ToConvexShape(), triangle.ToConvexShape()));
		collider.position = core::Vector3{ 0.2f, 0.2f, 0.101f };
		CHECK_FALSE(OverlapConvex(MakeConvexBox(ToWorld(collider)).ToConvexShape(), triangle.ToConvexShape()));
	}
} // namespace fangEngine::test
