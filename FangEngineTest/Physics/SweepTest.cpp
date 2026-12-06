/**
 * @file SweepTest.cpp
 * @brief スイープの3本のテスト
 * @details 手で計算した時刻・接点・法線と比べる。
 * 最後に乱数の配置で、重なりの判定と食い違わないかを見る。
 */
#include <cmath>
#include <random>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/ClosestPoint.h"
#include "Physics/Overlap.h"
#include "Physics/Sweep.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		// 隙間CONTACT_TOLERANCEのぶん、時刻は少し手前になる(近づく速さは2m以上)
		constexpr float TIME_TOLERANCE  = 1.0e-4f;
		constexpr float POINT_TOLERANCE = 1.0e-3f;

		// 半径0.5m、全高2mのカプセル。回さなければ芯はY軸に沿い、中心から0.5mに芯の端がある
		WorldCapsule MakeCapsule(const core::Vector3& center, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			CapsuleCollider collider;
			collider.position          = center;
			collider.rotation          = rotation;
			collider.radius            = 0.5f;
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

		core::Quaternion Turn(const core::Vector3& axis, float degrees)
		{
			return core::Quaternion::AngleAxis(axis, core::DegreesToRadians(degrees));
		}
	}


	TEST_CASE("球をカプセルへ: 横から当てると芯の中ほど、上から当てると半球の頂点で止まる")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		SweepHit           hit;

		// 中心どうしが半径の和1mになるx = -1で触れる。4m動くうちの2m
		REQUIRE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 4.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK(hit.time == doctest::Approx(0.5f).epsilon(TIME_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -0.5f, 0.0f, 0.0f }, POINT_TOLERANCE));

		// 芯の上端0.5mから半径の和1mのy = 1.5で触れる。2m動くうちの1.5m
		REQUIRE(SweepSphereCapsule(WorldSphere{ core::Vector3{ 0.0f, 3.0f, 0.0f }, 0.5f }, core::Vector3{ 0.0f, -2.0f, 0.0f }, capsule, hit));
		CHECK(hit.time == doctest::Approx(0.75f).epsilon(TIME_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("球をカプセルへ: 1mm横を通る移動、届かない移動、離れる移動は外れ")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		SweepHit           hit;

		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 1.001f }, 0.5f }, core::Vector3{ 6.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 1.999f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ -4.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3::ZERO, capsule, hit));
	}


	TEST_CASE("カプセルをカプセルへ: X軸で90度倒した相手に、芯が交わる位置で止まる")
	{
		// 相手の芯はZ軸に沿う。動く側の芯との最近点は、相手の中心(0, 0, 0)
		const WorldCapsule target = MakeCapsule(core::Vector3::ZERO, Turn(core::Vector3::RIGHT, 90.0f));
		SweepHit           hit;

		REQUIRE(SweepCapsuleCapsule(MakeCapsule(core::Vector3{ -3.0f, 0.0f, 0.0f }), core::Vector3{ 4.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.time == doctest::Approx(0.5f).epsilon(TIME_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -0.5f, 0.0f, 0.0f }, POINT_TOLERANCE));

		// 相手の芯の端(0, 0, ±0.5)から半径の和1mより外を通る
		CHECK_FALSE(SweepCapsuleCapsule(MakeCapsule(core::Vector3{ -3.0f, 0.0f, 1.501f }), core::Vector3{ 6.0f, 0.0f, 0.0f }, target, hit));
	}


	TEST_CASE("カプセルを箱へ: 落とすと上面、Z軸で45度回した箱には横の角で止まる")
	{
		SweepHit hit;

		// 下の半球の底(中心から1m下)が、y = 1の上面に届くまで1m
		REQUIRE(SweepCapsuleBox(MakeCapsule(core::Vector3{ 0.0f, 3.0f, 0.0f }), core::Vector3{ 0.0f, -2.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.time == doctest::Approx(0.5f).epsilon(TIME_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }, POINT_TOLERANCE));

		// 回さなければ、x = 1の面で止まる。3m − 1.5mで2m動くうちの1.5m
		REQUIRE(SweepCapsuleBox(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.time == doctest::Approx(0.75f).epsilon(TIME_TOLERANCE));

		// 回すと、Z軸に沿う辺が(√2, 0, 0)に出る。
		// 芯がx = √2 + 0.5に着くまでの時刻
		const float diagonal = std::sqrt(2.0f);
		REQUIRE(SweepCapsuleBox(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, MakeBox(Turn(core::Vector3::FORWARD, 45.0f)), hit));
		CHECK(hit.time == doctest::Approx((3.0f - diagonal - 0.5f) / 2.0f).epsilon(TIME_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ diagonal, 0.0f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("カプセルを箱へ: 上面に載ったまま横へ動かし続けても、上へ離れても当たらない")
	{
		// 下の半球の底がちょうどy = 1の上面に触れている
		WorldCapsule capsule = MakeCapsule(core::Vector3{ 0.0f, 2.0f, 0.0f });
		const WorldBox box   = MakeBox();
		SweepHit       hit;

		const core::Vector3 step{ 0.1f, 0.0f, 0.05f };
		for (int frame = 0; frame < 5; ++frame) {
			CHECK_FALSE(SweepCapsuleBox(capsule, step, box, hit));
			capsule.pointA += step;
			capsule.pointB += step;
		}
		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, box, hit));
	}


	TEST_CASE("カプセルを箱へ: 0.1mめり込んだ配置は、押し込むと時刻0、抜ける向きは外れ")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3{ 0.0f, 1.9f, 0.0f });
		const WorldBox     box     = MakeBox();
		SweepHit           hit;

		REQUIRE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, -1.0f, 0.0f }, box, hit));
		CHECK(hit.time == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));

		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, box, hit));
		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 1.0f, 0.0f, 0.0f }, box, hit));
	}


	TEST_CASE("カプセルを箱へ: 芯まで箱に入り込んだ配置は、向きが決まらないため外れ")
	{
		SweepHit hit;
		CHECK_FALSE(SweepCapsuleBox(MakeCapsule(core::Vector3::ZERO), core::Vector3{ 0.0f, -1.0f, 0.0f }, MakeBox(), hit));
	}


	namespace
	{
		// 乱数で形と移動を作る
		class RandomPlacement
		{
		public:
			float Range(float minimum, float maximum)
			{
				return std::uniform_real_distribution<float>(minimum, maximum)(m_engine);
			}

			core::Vector3 Point(float extent)
			{
				return core::Vector3{ Range(-extent, extent), Range(-extent, extent), Range(-extent, extent) };
			}

			core::Quaternion Rotation()
			{
				core::Vector3 axis = Point(1.0f);
				if (core::LengthSquared(axis) < 1.0e-4f) axis = core::Vector3::UP;
				return core::Quaternion::AngleAxis(core::Normalize(axis), Range(0.0f, core::PI * 2.0f));
			}

			WorldSphere Sphere()
			{
				return WorldSphere{ Point(3.0f), Range(0.2f, 1.0f) };
			}

			WorldCapsule Capsule()
			{
				CapsuleCollider collider;
				collider.position          = Point(3.0f);
				collider.rotation          = Rotation();
				collider.radius            = Range(0.2f, 1.0f);
				collider.halfSegmentLength = Range(0.0f, 1.5f);
				return ToWorld(collider);
			}

			WorldBox Box()
			{
				BoxCollider collider;
				collider.position = Point(3.0f);
				collider.rotation = Rotation();
				collider.halfSize = core::Vector3{ Range(0.1f, 2.0f), Range(0.1f, 2.0f), Range(0.1f, 2.0f) };
				return ToWorld(collider);
			}


		private:
			std::mt19937 m_engine{ 20261207u };
		};

		WorldSphere Shift(WorldSphere sphere, const core::Vector3& offset)
		{
			sphere.center += offset;
			return sphere;
		}

		WorldCapsule Shift(WorldCapsule capsule, const core::Vector3& offset)
		{
			capsule.pointA += offset;
			capsule.pointB += offset;
			return capsule;
		}

		core::Vector3 Center(const WorldSphere& sphere) { return sphere.center; }
		core::Vector3 Center(const WorldCapsule& capsule) { return (capsule.pointA + capsule.pointB) * 0.5f; }
		core::Vector3 Center(const WorldBox& box) { return box.center; }

		bool Overlap(const WorldSphere& a, const WorldCapsule& b) { return OverlapSphereCapsule(a, b); }
		bool Overlap(const WorldCapsule& a, const WorldCapsule& b) { return OverlapCapsuleCapsule(a, b); }
		bool Overlap(const WorldCapsule& a, const WorldBox& b) { return OverlapCapsuleBox(a, b); }

		bool Sweep(const WorldSphere& a, const core::Vector3& displacement, const WorldCapsule& b, SweepHit& hit) { return SweepSphereCapsule(a, displacement, b, hit); }
		bool Sweep(const WorldCapsule& a, const core::Vector3& displacement, const WorldCapsule& b, SweepHit& hit) { return SweepCapsuleCapsule(a, displacement, b, hit); }
		bool Sweep(const WorldCapsule& a, const core::Vector3& displacement, const WorldBox& b, SweepHit& hit) { return SweepCapsuleBox(a, displacement, b, hit); }

		// 表面どうしの隙間(負ならめり込み)
		float Gap(const WorldSphere& a, const WorldCapsule& b)
		{
			return core::Distance(a.center, ClosestPointOnSegment(a.center, b.pointA, b.pointB)) - a.radius - b.radius;
		}

		float Gap(const WorldCapsule& a, const WorldCapsule& b)
		{
			const ClosestPoints points = ClosestPointsSegmentSegment(a.pointA, a.pointB, b.pointA, b.pointB);
			return core::Distance(points.pointA, points.pointB) - a.radius - b.radius;
		}

		float Gap(const WorldCapsule& a, const WorldBox& b)
		{
			const ClosestPoints points = ClosestPointsSegmentBox(a.pointA, a.pointB, b);
			return core::Distance(points.pointA, points.pointB) - a.radius;
		}

		struct CrossCheckCount
		{
			int hits       = 0;
			int misses     = 0;
			int mismatches = 0;
		};

		/**
		 * @details 当たりなら、止まった時刻の隙間が0以上CONTACT_TOLERANCE以内。
		 * 外れなら、道筋を32等分したどの位置でも重ならない。始めから重なっている配置は数えない。
		 */
		template <typename TMoving, typename TTarget, typename TMakeMoving, typename TMakeTarget>
		CrossCheckCount CrossCheck(TMakeMoving&& makeMoving, TMakeTarget&& makeTarget, RandomPlacement& random)
		{
			// 最近点の距離はfloatなので、少し誤差を見込む
			constexpr float GAP_ERROR      = 1.0e-5f;
			constexpr int   PLACEMENTS     = 1000;
			constexpr int   PATH_DIVISIONS = 32;

			CrossCheckCount count;
			for (int placement = 0; placement < PLACEMENTS; ++placement) {
				// だいたい相手のほうへ動かす。
				// 長さと向きをばらして、届く・届かない・かすめるを混ぜる。
				const TMoving       moving       = makeMoving();
				const TTarget       target       = makeTarget();
				const core::Vector3 displacement = (Center(target) - Center(moving)) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
				if (Overlap(moving, target)) continue;

				SweepHit hit;
				if (Sweep(moving, displacement, target, hit)) {
					++count.hits;
					const float gap = Gap(Shift(moving, displacement * hit.time), target);
					if (gap < -GAP_ERROR || CONTACT_TOLERANCE + GAP_ERROR < gap) ++count.mismatches;
					continue;
				}

				++count.misses;
				for (int division = 0; division <= PATH_DIVISIONS; ++division) {
					const float rate = static_cast<float>(division) / PATH_DIVISIONS;
					if (Overlap(Shift(moving, displacement * rate), target)) {
						++count.mismatches;
						break;
					}
				}
			}
			return count;
		}
	}


	TEST_CASE("突き合わせ: 乱数の1000配置で、スイープの答えと重なりの答えが食い違わない")
	{
		RandomPlacement random;

		SUBCASE("球とカプセル")
		{
			const CrossCheckCount count = CrossCheck<WorldSphere, WorldCapsule>([&] { return random.Sphere(); }, [&] { return random.Capsule(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("カプセルとカプセル")
		{
			const CrossCheckCount count = CrossCheck<WorldCapsule, WorldCapsule>([&] { return random.Capsule(); }, [&] { return random.Capsule(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("カプセルと箱")
		{
			const CrossCheckCount count = CrossCheck<WorldCapsule, WorldBox>([&] { return random.Capsule(); }, [&] { return random.Box(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
	}
} // namespace fangEngine::test
