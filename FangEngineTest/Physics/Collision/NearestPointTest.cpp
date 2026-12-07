/**
 * @file NearestPointTest.cpp
 * @brief 最近点の部品のテスト。答えは手で計算した値
 */
#include <cmath>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Collision/NearestPoint.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		// 中心が原点で、1辺2mの箱
		WorldBox MakeUnitBox()
		{
			return WorldBox{ core::Vector3::ZERO, core::Vector3::RIGHT, core::Vector3::UP, core::Vector3::FORWARD, core::Vector3::ONE };
		}

		// Y軸で45度回した、1辺2mの箱
		WorldBox MakeTurnedBox()
		{
			const core::Quaternion rotation = core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(45.0f));
			return WorldBox{
				core::Vector3::ZERO,
				core::Rotate(rotation, core::Vector3::RIGHT),
				core::Vector3::UP,
				core::Rotate(rotation, core::Vector3::FORWARD),
				core::Vector3::ONE,
			};
		}

		// y = 0の床の上の、直角を原点に置いた三角形
		constexpr WorldTriangle FLOOR_TRIANGLE{ core::Vector3::ZERO, core::Vector3{ 2.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 0.0f, 2.0f } };

		float ComputeDistance(const NearestPoints& points) { return core::Distance(points.pointA, points.pointB); }
	}


	TEST_CASE("点と線分: 線分の途中、端を越えた所、長さ0の線分")
	{
		const core::Vector3 start{ 0.0f, 0.0f, 0.0f };
		const core::Vector3 end{ 4.0f, 0.0f, 0.0f };

		CHECK(IsNear(FindNearestPointOnSegment(core::Vector3{ 1.0f, 3.0f, 0.0f }, start, end), core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(FindNearestPointOnSegment(core::Vector3{ 6.0f, 1.0f, 0.0f }, start, end), end));
		CHECK(IsNear(FindNearestPointOnSegment(core::Vector3{ -2.0f, 1.0f, 0.0f }, start, end), start));
		CHECK(IsNear(FindNearestPointOnSegment(core::Vector3{ 5.0f, 5.0f, 5.0f }, start, start), start));
	}


	TEST_CASE("点と箱: 外の点は面か角へ寄り、中の点はそのまま")
	{
		const WorldBox box = MakeUnitBox();
		CHECK(IsNear(FindNearestPointOnBox(core::Vector3{ 3.0f, 0.5f, 0.0f }, box), core::Vector3{ 1.0f, 0.5f, 0.0f }));
		CHECK(IsNear(FindNearestPointOnBox(core::Vector3{ 3.0f, 3.0f, 3.0f }, box), core::Vector3{ 1.0f, 1.0f, 1.0f }));
		CHECK(IsNear(FindNearestPointOnBox(core::Vector3{ 0.5f, -0.5f, 0.2f }, box), core::Vector3{ 0.5f, -0.5f, 0.2f }));
	}


	TEST_CASE("点と箱: 45度回した箱では、X軸の上の点は角へ寄る")
	{
		const core::Vector3 nearest = FindNearestPointOnBox(core::Vector3{ 5.0f, 0.0f, 0.0f }, MakeTurnedBox());
		CHECK(IsNear(nearest, core::Vector3{ std::sqrt(2.0f), 0.0f, 0.0f }));
	}


	TEST_CASE("線分と線分: ねじれの位置では、両方の途中の点が組になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegments(
			core::Vector3{ -1.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f },
			core::Vector3{ 0.0f, 1.0f, -1.0f }, core::Vector3{ 0.0f, 1.0f, 1.0f });
		CHECK(IsNear(points.pointA, core::Vector3{ 0.0f, 0.0f, 0.0f }));
		CHECK(IsNear(points.pointB, core::Vector3{ 0.0f, 1.0f, 0.0f }));
	}


	TEST_CASE("線分と線分: 平行でずれて並ぶと、向かい合う端点が組になる。向きを逆にしても同じ")
	{
		const core::Vector3 startA{ 0.0f, 0.0f, 0.0f };
		const core::Vector3 endA{ 1.0f, 0.0f, 0.0f };
		const core::Vector3 startB{ 2.0f, 1.0f, 0.0f };
		const core::Vector3 endB{ 3.0f, 1.0f, 0.0f };

		const NearestPoints points = FindNearestPointsBetweenSegments(startA, endA, startB, endB);
		CHECK(IsNear(points.pointA, endA));
		CHECK(IsNear(points.pointB, startB));

		const NearestPoints reversed = FindNearestPointsBetweenSegments(startA, endA, endB, startB);
		CHECK(IsNear(reversed.pointA, endA));
		CHECK(IsNear(reversed.pointB, startB));
	}


	TEST_CASE("線分と線分: 平行で片方がもう片方を含むと、距離は線どうしの間隔になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegments(
			core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 4.0f, 0.0f, 0.0f },
			core::Vector3{ 1.0f, 1.0f, 0.0f }, core::Vector3{ 2.0f, 1.0f, 0.0f });
		CHECK(ComputeDistance(points) == doctest::Approx(1.0f));
		CHECK(points.pointA.x == doctest::Approx(points.pointB.x));
	}


	TEST_CASE("線分と線分: 平行に近く途中で交わる線分は、floatで丸めず距離0になる")
	{
		// floatの内積では分母a·e − b²が0に丸まり、平行として端点の組を返してしまう配置
		const NearestPoints points = FindNearestPointsBetweenSegments(
			core::Vector3{ -10.0f, 0.0f, 0.0f }, core::Vector3{ 10.0f, 0.0f, 0.0f },
			core::Vector3{ -10.0f, -0.0005f, 0.0f }, core::Vector3{ 10.0f, 0.0005f, 0.0f });
		CHECK(ComputeDistance(points) < 1e-5f);
		CHECK(IsNear(points.pointA, core::Vector3::ZERO, 1e-4f));
	}


	TEST_CASE("線分と線分: 長さ0の線分は点として扱う")
	{
		const core::Vector3 point{ 0.0f, 1.0f, 0.0f };
		const core::Vector3 start{ -1.0f, 0.0f, 0.0f };
		const core::Vector3 end{ 1.0f, 0.0f, 0.0f };

		const NearestPoints pointFirst = FindNearestPointsBetweenSegments(point, point, start, end);
		CHECK(IsNear(pointFirst.pointA, point));
		CHECK(IsNear(pointFirst.pointB, core::Vector3::ZERO));

		const NearestPoints pointSecond = FindNearestPointsBetweenSegments(start, end, point, point);
		CHECK(IsNear(pointSecond.pointA, core::Vector3::ZERO));
		CHECK(IsNear(pointSecond.pointB, point));

		const NearestPoints bothPoints = FindNearestPointsBetweenSegments(point, point, start, start);
		CHECK(IsNear(bothPoints.pointA, point));
		CHECK(IsNear(bothPoints.pointB, start));
	}


	TEST_CASE("線分と箱: 貫く線分は、箱に入る点が両方の点になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3{ 5.0f, 0.0f, 0.0f }, MakeUnitBox());
		CHECK(IsNear(points.pointA, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(points.pointB, core::Vector3{ -1.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("線分と箱: 箱の中にある線分は、始点で距離0になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 0.5f, 0.0f, 0.0f }, MakeUnitBox());
		CHECK(IsNear(points.pointA, core::Vector3::ZERO));
		CHECK(ComputeDistance(points) == doctest::Approx(0.0f));
	}


	TEST_CASE("線分と箱: 45度回した箱を貫くと、角から入る")
	{
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3{ 5.0f, 0.0f, 0.0f }, MakeTurnedBox());
		CHECK(IsNear(points.pointA, core::Vector3{ -std::sqrt(2.0f), 0.0f, 0.0f }));
	}


	TEST_CASE("線分と箱: 面と平行に外を通る線分は、面までの距離になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(core::Vector3{ -5.0f, 2.0f, 0.0f }, core::Vector3{ 5.0f, 2.0f, 0.0f }, MakeUnitBox());
		CHECK(ComputeDistance(points) == doctest::Approx(1.0f));
		CHECK(points.pointB.y == doctest::Approx(1.0f));
	}


	TEST_CASE("線分と箱: 線分の途中が角に最も近いときは、端点ではなく途中の点を返す")
	{
		// 線分x + y = 3(z = 2)で、角(1, 1, 1)にいちばん近いのは途中の(1.5, 1.5, 2)
		const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(core::Vector3{ 3.0f, 0.0f, 2.0f }, core::Vector3{ 0.0f, 3.0f, 2.0f }, MakeUnitBox());
		CHECK(IsNear(points.pointA, core::Vector3{ 1.5f, 1.5f, 2.0f }));
		CHECK(IsNear(points.pointB, core::Vector3{ 1.0f, 1.0f, 1.0f }));
	}


	TEST_CASE("点と三角形: 面の上の点は真下へ、辺と頂点の外の点はその辺と頂点へ寄る。裏からも同じ")
	{
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 0.5f, 1.0f, 0.5f }, FLOOR_TRIANGLE), core::Vector3{ 0.5f, 0.0f, 0.5f }));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 0.5f, -1.0f, 0.5f }, FLOOR_TRIANGLE), core::Vector3{ 0.5f, 0.0f, 0.5f }));

		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ -1.0f, 1.0f, -1.0f }, FLOOR_TRIANGLE), core::Vector3::ZERO));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 3.0f, 0.0f, -1.0f }, FLOOR_TRIANGLE), core::Vector3{ 2.0f, 0.0f, 0.0f }));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ -1.0f, 0.0f, 3.0f }, FLOOR_TRIANGLE), core::Vector3{ 0.0f, 0.0f, 2.0f }));

		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 1.0f, 2.0f, -1.0f }, FLOOR_TRIANGLE), core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ -1.0f, 0.0f, 1.0f }, FLOOR_TRIANGLE), core::Vector3{ 0.0f, 0.0f, 1.0f }));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 2.0f, 0.5f, 2.0f }, FLOOR_TRIANGLE), core::Vector3{ 1.0f, 0.0f, 1.0f }));
	}


	TEST_CASE("点と三角形: 3点が1直線に並んだ三角形では、線の上の点になる")
	{
		const WorldTriangle flat{ core::Vector3::ZERO, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 2.0f, 0.0f, 0.0f } };
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 1.5f, 1.0f, 0.0f }, flat), core::Vector3{ 1.5f, 0.0f, 0.0f }));
		CHECK(IsNear(FindNearestPointOnTriangle(core::Vector3{ 3.0f, 0.0f, 0.0f }, flat), core::Vector3{ 2.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("線分と三角形: 面を貫く線分は、貫く点が両方の点になる。端が面の延長に触れても、三角形の外なら貫かない")
	{
		const NearestPoints straight = FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 0.5f, 1.0f, 0.5f }, core::Vector3{ 0.5f, -1.0f, 0.5f }, FLOOR_TRIANGLE);
		CHECK(IsNear(straight.pointA, core::Vector3{ 0.5f, 0.0f, 0.5f }));
		CHECK(IsNear(straight.pointB, core::Vector3{ 0.5f, 0.0f, 0.5f }));

		const NearestPoints slanted = FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 0.0f, 1.0f, 0.5f }, core::Vector3{ 1.0f, -1.0f, 0.5f }, FLOOR_TRIANGLE);
		CHECK(IsNear(slanted.pointA, core::Vector3{ 0.5f, 0.0f, 0.5f }));
		CHECK(IsNear(slanted.pointB, core::Vector3{ 0.5f, 0.0f, 0.5f }));

		// (3, 0, 3)から斜辺の中点(1, 0, 1)まで
		const NearestPoints outside = FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 3.0f, 0.0f, 3.0f }, core::Vector3{ 3.0f, 1.0f, 3.0f }, FLOOR_TRIANGLE);
		CHECK(ComputeDistance(outside) == doctest::Approx(std::sqrt(8.0f)));
	}


	TEST_CASE("線分と三角形: 面と平行に上を通る線分は、面までの距離になる")
	{
		const NearestPoints points = FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 0.2f, 1.0f, 0.2f }, core::Vector3{ 0.8f, 1.0f, 0.2f }, FLOOR_TRIANGLE);
		CHECK(ComputeDistance(points) == doctest::Approx(1.0f));
		CHECK(points.pointB.y == doctest::Approx(0.0f));
	}


	TEST_CASE("線分と三角形: 線分の途中が辺に最も近いときは、端点ではなく途中の点を返す")
	{
		// 斜辺の外に立てた線分。高さ0の点が斜辺の中点(1, 0, 1)にいちばん近い
		const NearestPoints points = FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 1.5f, 0.5f, 1.5f }, core::Vector3{ 1.5f, -0.5f, 1.5f }, FLOOR_TRIANGLE);
		CHECK(IsNear(points.pointA, core::Vector3{ 1.5f, 0.0f, 1.5f }));
		CHECK(IsNear(points.pointB, core::Vector3{ 1.0f, 0.0f, 1.0f }));
	}


	TEST_CASE("線分と三角形: 面の中に寝た線分は距離0、長さ0の線分は点として扱う")
	{
		CHECK(ComputeDistance(FindNearestPointsBetweenSegmentAndTriangle(core::Vector3{ 0.2f, 0.0f, 0.2f }, core::Vector3{ 0.6f, 0.0f, 0.2f }, FLOOR_TRIANGLE)) == doctest::Approx(0.0f));

		const core::Vector3 point{ 0.5f, 1.0f, 0.5f };
		const NearestPoints points = FindNearestPointsBetweenSegmentAndTriangle(point, point, FLOOR_TRIANGLE);
		CHECK(IsNear(points.pointA, point));
		CHECK(IsNear(points.pointB, core::Vector3{ 0.5f, 0.0f, 0.5f }));
	}
} // namespace fangEngine::test
