/**
 * @file SweepTest.cpp
 * @brief スイープの10本のテスト
 * @details 手で計算した進めた割合・接点・法線と比べる。
 * 最後に乱数の配置で、重なりの判定と食い違わないか、保守的前進が解析解と食い違わないかを見る。
 */
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <random>
#include <vector>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Collision/ConservativeAdvancement.h"
#include "Physics/Collision/NearestPoint.h"
#include "Physics/Collision/Overlap.h"
#include "Physics/Collision/Sweep.h"
#include "Physics/Shape/Collider.h"
#include "Physics/TestMesh.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		// 隙間CONTACT_TOLERANCEのぶん、進めた割合は少し手前になる(近づく速さは2m以上)
		constexpr float MOVE_RATIO_TOLERANCE = 1.0e-4f;
		constexpr float POINT_TOLERANCE      = 1.0e-3f;

		// 半径0.5m、全高2mのカプセル。回さなければ芯はY軸に沿い、中心から0.5mに芯の端がある
		WorldCapsule MakeCapsule(const core::Vector3& center, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			CapsuleCollider collider;
			collider.position = center;
			collider.rotation = rotation;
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

		WorldBox MakeBoxAt(const core::Vector3& center, const core::Vector3& halfSize = core::Vector3::ONE, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			BoxCollider collider;
			collider.position = center;
			collider.rotation = rotation;
			collider.halfSize = halfSize;
			return ToWorld(collider);
		}

		core::Quaternion Turn(const core::Vector3& axis, float degrees)
		{
			return core::Quaternion::AngleAxis(axis, core::DegreesToRadians(degrees));
		}

		// y = 0の、-2から2までを1m四方の升に分けた床。升はx = zの向きの対角線で2枚に分ける
		MeshCollider MakeGridFloorMesh()
		{
			constexpr int CELLS = 4;
			std::vector<core::Vector3> vertices;
			for (int z = 0; z <= CELLS; ++z) {
				for (int x = 0; x <= CELLS; ++x) {
					vertices.push_back(core::Vector3{ static_cast<float>(x - 2), 0.0f, static_cast<float>(z - 2) });
				}
			}

			std::vector<std::uint32_t> indices;
			for (int z = 0; z < CELLS; ++z) {
				for (int x = 0; x < CELLS; ++x) {
					const std::uint32_t corner = static_cast<std::uint32_t>(z * (CELLS + 1) + x);
					const std::uint32_t right = corner + 1;
					const std::uint32_t far = corner + CELLS + 1;
					const std::uint32_t farRight = far + 1;
					indices.insert(indices.end(), { corner, right, farRight, corner, farRight, far });
				}
			}
			return MakeMesh(vertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		}

		// x、zが-2から2の床と、x = 2に立つ高さ3mの壁を、1つのメッシュにしたもの
		MeshCollider MakeFloorAndWallMesh()
		{
			const std::array<core::Vector3, 6> vertices = {
				core::Vector3{ -2.0f, 0.0f, -2.0f },
				core::Vector3{ 2.0f, 0.0f, -2.0f },
				core::Vector3{ 2.0f, 0.0f, 2.0f },
				core::Vector3{ -2.0f, 0.0f, 2.0f },
				core::Vector3{ 2.0f, 3.0f, -2.0f },
				core::Vector3{ 2.0f, 3.0f, 2.0f },
			};
			const std::array<std::uint32_t, 12> indices = { 0, 1, 2, 0, 2, 3, 1, 4, 5, 1, 5, 2 };
			return MakeMesh(vertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		}

		void MoveCapsule(WorldCapsule& capsule, const core::Vector3& offset)
		{
			capsule.pointA += offset;
			capsule.pointB += offset;
		}
	}


	TEST_CASE("球を球へ: 正面から当てると中心を結ぶ線の上、ずらして当てると斜めの法線で止まる")
	{
		const WorldSphere target{ core::Vector3::ZERO, 0.3f };
		SweepHit hit;

		// 中心どうしが半径の和0.8mになるx = -0.8で触れる。4m動くうちの2.2m
		REQUIRE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 4.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.55f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -0.3f, 0.0f, 0.0f }, POINT_TOLERANCE));

		// y = 0.4を通ると、x² + 0.4² = 0.8²のx = -√0.48で触れる
		const float contactX = -std::sqrt(0.48f);
		const core::Vector3 normal = core::Vector3{ contactX, 0.4f, 0.0f } / 0.8f;
		REQUIRE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.4f, 0.0f }, 0.5f }, core::Vector3{ 4.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == doctest::Approx((contactX + 3.0f) / 4.0f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, normal, POINT_TOLERANCE));
		CHECK(IsNear(hit.position, normal * 0.3f, POINT_TOLERANCE));
	}


	TEST_CASE("球を球へ: 1mm横を通る移動、届かない移動、離れる移動、動かない移動は外れ")
	{
		const WorldSphere target{ core::Vector3::ZERO, 0.3f };
		SweepHit hit;

		CHECK_FALSE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.801f }, 0.5f }, core::Vector3{ 6.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 2.199f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ -4.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepSphereSphere(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3::ZERO, target, hit));
	}


	TEST_CASE("球を球へ: めり込んだ配置は、近づくと割合0、離れる向きと面に沿う向きは外れ。中心が重なれば外れ")
	{
		const WorldSphere target{ core::Vector3::ZERO, 0.3f };
		const WorldSphere moving{ core::Vector3{ -0.7f, 0.0f, 0.0f }, 0.5f };
		SweepHit hit;

		REQUIRE(SweepSphereSphere(moving, core::Vector3{ 1.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));

		CHECK_FALSE(SweepSphereSphere(moving, core::Vector3{ -1.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepSphereSphere(moving, core::Vector3{ 0.0f, 1.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepSphereSphere(WorldSphere{ core::Vector3::ZERO, 0.5f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, target, hit));
	}


	TEST_CASE("球をカプセルへ: 横から当てると芯の中ほど、上から当てると半球の頂点で止まる")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		SweepHit hit;

		// 中心どうしが半径の和1mになるx = -1で触れる。4m動くうちの2m
		REQUIRE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 4.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -0.5f, 0.0f, 0.0f }, POINT_TOLERANCE));

		// 芯の上端0.5mから半径の和1mのy = 1.5で触れる。2m動くうちの1.5m
		REQUIRE(SweepSphereCapsule(WorldSphere{ core::Vector3{ 0.0f, 3.0f, 0.0f }, 0.5f }, core::Vector3{ 0.0f, -2.0f, 0.0f }, capsule, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.75f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("球をカプセルへ: 1mm横を通る移動、届かない移動、離れる移動は外れ")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		SweepHit hit;

		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 1.001f }, 0.5f }, core::Vector3{ 6.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ 1.999f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ -4.0f, 0.0f, 0.0f }, capsule, hit));
		CHECK_FALSE(SweepSphereCapsule(WorldSphere{ core::Vector3{ -3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3::ZERO, capsule, hit));
	}


	TEST_CASE("球を箱へ: 落とすと上面、Z軸で45度回した箱には横の角で止まる")
	{
		SweepHit hit;

		// 球の底(中心から0.5m下)が、y = 1の上面に届くまで1.5m
		REQUIRE(SweepSphereBox(WorldSphere{ core::Vector3{ 0.0f, 3.0f, 0.0f }, 0.5f }, core::Vector3{ 0.0f, -2.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.75f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }, POINT_TOLERANCE));

		// 回すと、Z軸に沿う辺が(√2, 0, 0)に出る。
		// 中心がx = √2 + 0.5に着くまでの割合
		const float diagonal = std::sqrt(2.0f);
		REQUIRE(SweepSphereBox(WorldSphere{ core::Vector3{ 3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ -2.0f, 0.0f, 0.0f }, MakeBox(Turn(core::Vector3::FORWARD, 45.0f)), hit));
		CHECK(hit.moveRatio == doctest::Approx((3.0f - diagonal - 0.5f) / 2.0f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ diagonal, 0.0f, 0.0f }, POINT_TOLERANCE));

		// 回さなければ、球は辺の外を1mm離れて通り過ぎる
		CHECK_FALSE(SweepSphereBox(WorldSphere{ core::Vector3{ 3.0f, 1.501f, 0.0f }, 0.5f }, core::Vector3{ -6.0f, 0.0f, 0.0f }, MakeBox(), hit));
	}


	TEST_CASE("球を箱へ: 上面に載ったまま横へ動かしても、上へ離れても当たらない。押しつけると割合0")
	{
		const WorldSphere sphere{ core::Vector3{ 0.0f, 1.5f, 0.0f }, 0.5f };
		const WorldBox box = MakeBox();
		SweepHit hit;

		CHECK_FALSE(SweepSphereBox(sphere, core::Vector3{ 0.1f, 0.0f, 0.05f }, box, hit));
		CHECK_FALSE(SweepSphereBox(sphere, core::Vector3{ 0.0f, 1.0f, 0.0f }, box, hit));

		REQUIRE(SweepSphereBox(sphere, core::Vector3{ 0.0f, -1.0f, 0.0f }, box, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
	}


	TEST_CASE("球をメッシュへ: 箱の形のメッシュには、箱と同じ割合・接点・法線で止まる。上面の継ぎ目に落としても、Z軸で45度回しても同じ")
	{
		const auto checkSameAsBox = [](const WorldSphere& sphere, const core::Vector3& displacement, const core::Quaternion& rotation) {
			const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO, core::Vector3::ONE, rotation);
			SweepHit boxHit;
			SweepHit meshHit;
			REQUIRE(SweepSphereBox(sphere, displacement, MakeBox(rotation), boxHit));
			REQUIRE(SweepSphereMesh(sphere, displacement, ToWorld(boxMesh), meshHit));
			CHECK(meshHit.moveRatio == doctest::Approx(boxHit.moveRatio).epsilon(MOVE_RATIO_TOLERANCE));
			CHECK(IsNear(meshHit.normal, boxHit.normal, POINT_TOLERANCE));
			CHECK(IsNear(meshHit.position, boxHit.position, POINT_TOLERANCE));
		};

		// 上面の対角線はちょうど原点の真上を通る
		checkSameAsBox(WorldSphere{ core::Vector3{ 0.0f, 3.0f, 0.0f }, 0.5f }, core::Vector3{ 0.0f, -2.0f, 0.0f }, core::Quaternion::IDENTITY);
		checkSameAsBox(WorldSphere{ core::Vector3{ 3.0f, 0.0f, 0.0f }, 0.5f }, core::Vector3{ -2.0f, 0.0f, 0.0f }, Turn(core::Vector3::FORWARD, 45.0f));
		checkSameAsBox(WorldSphere{ core::Vector3{ 3.0f, 3.0f, 3.0f }, 0.5f }, core::Vector3{ -2.0f, -2.0f, -2.0f }, core::Quaternion::IDENTITY);

		SweepHit hit;
		const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO);
		CHECK_FALSE(SweepSphereMesh(WorldSphere{ core::Vector3{ 3.0f, 1.501f, 0.0f }, 0.5f }, core::Vector3{ -6.0f, 0.0f, 0.0f }, ToWorld(boxMesh), hit));
	}


	TEST_CASE("球をメッシュへ: 三角形2枚の床に載ったまま継ぎ目をまたいでも、上へ離れても当たらない。押しつけると割合0")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 2.0f);
		const WorldMesh mesh = ToWorld(floor);
		SweepHit hit;

		// 継ぎ目はx = zの対角線。x < zの側からx > zの側へ渡る
		WorldSphere sphere{ core::Vector3{ -0.5f, 0.5f, 0.3f }, 0.5f };
		const core::Vector3 step{ 0.2f, 0.0f, 0.05f };
		for (int frame = 0; frame < 10; ++frame) {
			CHECK_FALSE(SweepSphereMesh(sphere, step, mesh, hit));
			sphere.center += step;
		}
		CHECK_FALSE(SweepSphereMesh(sphere, core::Vector3{ 0.0f, 1.0f, 0.0f }, mesh, hit));

		REQUIRE(SweepSphereMesh(sphere, core::Vector3{ 0.0f, -1.0f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
	}


	TEST_CASE("カプセルをカプセルへ: X軸で90度倒した相手に、芯が交わる位置で止まる")
	{
		// 相手の芯はZ軸に沿う。動く側の芯との最近点は、相手の中心(0, 0, 0)
		const WorldCapsule target = MakeCapsule(core::Vector3::ZERO, Turn(core::Vector3::RIGHT, 90.0f));
		SweepHit hit;

		REQUIRE(SweepCapsuleCapsule(MakeCapsule(core::Vector3{ -3.0f, 0.0f, 0.0f }), core::Vector3{ 4.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f).epsilon(MOVE_RATIO_TOLERANCE));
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
		CHECK(hit.moveRatio == doctest::Approx(0.5f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 1.0f, 0.0f }, POINT_TOLERANCE));

		// 回さなければ、x = 1の面で止まる。3m − 1.5mで2m動くうちの1.5m
		REQUIRE(SweepCapsuleBox(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.75f).epsilon(MOVE_RATIO_TOLERANCE));

		// 回すと、Z軸に沿う辺が(√2, 0, 0)に出る。
		// 芯がx = √2 + 0.5に着くまでの割合
		const float diagonal = std::sqrt(2.0f);
		REQUIRE(SweepCapsuleBox(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, MakeBox(Turn(core::Vector3::FORWARD, 45.0f)), hit));
		CHECK(hit.moveRatio == doctest::Approx((3.0f - diagonal - 0.5f) / 2.0f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ diagonal, 0.0f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("カプセルを箱へ: 上面に載ったまま横へ動かし続けても、上へ離れても当たらない")
	{
		// 下の半球の底がちょうどy = 1の上面に触れている
		WorldCapsule capsule = MakeCapsule(core::Vector3{ 0.0f, 2.0f, 0.0f });
		const WorldBox box = MakeBox();
		SweepHit hit;

		const core::Vector3 step{ 0.1f, 0.0f, 0.05f };
		for (int frame = 0; frame < 5; ++frame) {
			CHECK_FALSE(SweepCapsuleBox(capsule, step, box, hit));
			capsule.pointA += step;
			capsule.pointB += step;
		}
		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, box, hit));
	}


	TEST_CASE("カプセルを箱へ: 0.1mめり込んだ配置は、押し込むと割合0、抜ける向きは外れ")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3{ 0.0f, 1.9f, 0.0f });
		const WorldBox box = MakeBox();
		SweepHit hit;

		REQUIRE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, -1.0f, 0.0f }, box, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));

		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, box, hit));
		CHECK_FALSE(SweepCapsuleBox(capsule, core::Vector3{ 1.0f, 0.0f, 0.0f }, box, hit));
	}


	TEST_CASE("カプセルを箱へ: 芯まで箱に入り込んだ配置は、向きが決まらないため外れ")
	{
		SweepHit hit;
		CHECK_FALSE(SweepCapsuleBox(MakeCapsule(core::Vector3::ZERO), core::Vector3{ 0.0f, -1.0f, 0.0f }, MakeBox(), hit));
	}


	TEST_CASE("カプセルをメッシュへ: 箱の形のメッシュには、箱と同じ割合・接点・法線で止まる。Z軸で45度回しても同じ")
	{
		const auto sweepBoth = [](const WorldCapsule& capsule, const core::Vector3& displacement, const core::Quaternion& rotation, SweepHit& boxHit, SweepHit& meshHit) {
			const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO, core::Vector3::ONE, rotation);
			REQUIRE(SweepCapsuleBox(capsule, displacement, MakeBox(rotation), boxHit));
			REQUIRE(SweepCapsuleMesh(capsule, displacement, ToWorld(boxMesh), meshHit));
			CHECK(meshHit.moveRatio == doctest::Approx(boxHit.moveRatio).epsilon(MOVE_RATIO_TOLERANCE));
			CHECK(IsNear(meshHit.normal, boxHit.normal, POINT_TOLERANCE));
		};

		SweepHit boxHit;
		SweepHit meshHit;
		sweepBoth(MakeCapsule(core::Vector3{ 0.0f, 3.0f, 0.0f }), core::Vector3{ 0.0f, -2.0f, 0.0f }, core::Quaternion::IDENTITY, boxHit, meshHit);
		CHECK(IsNear(meshHit.position, boxHit.position, POINT_TOLERANCE));
		sweepBoth(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, Turn(core::Vector3::FORWARD, 45.0f), boxHit, meshHit);
		CHECK(IsNear(meshHit.position, boxHit.position, POINT_TOLERANCE));

		// 芯が面と平行なので、触れるのは線になる。接点はその線のどこかなので比べない
		sweepBoth(MakeCapsule(core::Vector3{ 3.0f, 0.0f, 0.0f }), core::Vector3{ -2.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, boxHit, meshHit);
		CHECK(meshHit.position.x == doctest::Approx(1.0f));
	}


	TEST_CASE("カプセルをメッシュへ: 三角形2枚の床に載ったまま継ぎ目をまたいでも、上へ離れても当たらない")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 2.0f);
		const WorldMesh mesh = ToWorld(floor);
		SweepHit hit;

		WorldCapsule capsule = MakeCapsule(core::Vector3{ -0.5f, 1.0f, 0.3f });
		const core::Vector3 step{ 0.2f, 0.0f, 0.05f };
		for (int frame = 0; frame < 10; ++frame) {
			CHECK_FALSE(SweepCapsuleMesh(capsule, step, mesh, hit));
			capsule.pointA += step;
			capsule.pointB += step;
		}
		CHECK_FALSE(SweepCapsuleMesh(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, mesh, hit));
	}


	TEST_CASE("メッシュの継ぎ目: 格子の床を、中の頂点の上を通って歩いても当たらない")
	{
		const MeshCollider grid = MakeGridFloorMesh();
		const WorldMesh mesh = ToWorld(grid);
		SweepHit hit;

		// (-1, 0, -1)、(0, 0, 0)、(1, 0, 1)の頂点の真上を通る
		const core::Vector3 step{ 0.1f, 0.0f, 0.1f };
		WorldSphere sphere{ core::Vector3{ -1.5f, 0.5f, -1.5f }, 0.5f };
		WorldCapsule capsule = MakeCapsule(core::Vector3{ -1.5f, 1.0f, -1.5f });
		for (int frame = 0; frame < 30; ++frame) {
			CHECK_FALSE(SweepSphereMesh(sphere, step, mesh, hit));
			CHECK_FALSE(SweepCapsuleMesh(capsule, step, mesh, hit));
			sphere.center += step;
			MoveCapsule(capsule, step);
		}
	}


	TEST_CASE("メッシュの継ぎ目: 寝かせたカプセルを、継ぎ目と平行に動かしても、斜めに動かしても当たらない")
	{
		const MeshCollider grid = MakeGridFloorMesh();
		const WorldMesh mesh = ToWorld(grid);
		SweepHit hit;

		// 芯がx軸に沿う。z = 0の升の境目の真上に置き、境目に沿って動かす
		WorldCapsule alongSeam = MakeCapsule(core::Vector3{ -1.0f, 0.5f, 0.0f }, Turn(core::Vector3::FORWARD, 90.0f));
		WorldCapsule acrossSeams = MakeCapsule(core::Vector3{ -1.0f, 0.5f, -1.0f }, Turn(core::Vector3::FORWARD, 90.0f));
		for (int frame = 0; frame < 20; ++frame) {
			CHECK_FALSE(SweepCapsuleMesh(alongSeam, core::Vector3{ 0.1f, 0.0f, 0.0f }, mesh, hit));
			CHECK_FALSE(SweepCapsuleMesh(acrossSeams, core::Vector3{ 0.05f, 0.0f, 0.1f }, mesh, hit));
			MoveCapsule(alongSeam, core::Vector3{ 0.1f, 0.0f, 0.0f });
			MoveCapsule(acrossSeams, core::Vector3{ 0.05f, 0.0f, 0.1f });
		}
	}


	TEST_CASE("メッシュの継ぎ目: 床と壁の凹んだ角では、床に載ったまま壁に当たる")
	{
		const MeshCollider floorAndWall = MakeFloorAndWallMesh();
		const WorldMesh mesh = ToWorld(floorAndWall);
		SweepHit hit;

		// 球の中心がx = 1.5に着くまで、3m動くうちの1.5m
		REQUIRE(SweepSphereMesh(WorldSphere{ core::Vector3{ 0.0f, 0.5f, 0.0f }, 0.5f }, core::Vector3{ 3.0f, 0.0f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));

		REQUIRE(SweepCapsuleMesh(MakeCapsule(core::Vector3{ 0.0f, 1.0f, 0.0f }), core::Vector3{ 3.0f, 0.0f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f).epsilon(MOVE_RATIO_TOLERANCE));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("カプセルをメッシュへ: 0.1mめり込んだ配置は、押し込むと割合0、抜ける向きは外れ。芯が床を貫けば外れ")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 2.0f);
		const WorldMesh mesh = ToWorld(floor);
		SweepHit hit;

		const WorldCapsule capsule = MakeCapsule(core::Vector3{ 0.5f, 0.9f, -0.5f });
		REQUIRE(SweepCapsuleMesh(capsule, core::Vector3{ 0.0f, -1.0f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK_FALSE(SweepCapsuleMesh(capsule, core::Vector3{ 0.0f, 1.0f, 0.0f }, mesh, hit));
		CHECK_FALSE(SweepCapsuleMesh(capsule, core::Vector3{ 1.0f, 0.0f, 0.0f }, mesh, hit));

		CHECK_FALSE(SweepCapsuleMesh(MakeCapsule(core::Vector3{ 0.5f, 0.0f, -0.5f }), core::Vector3{ 0.0f, -1.0f, 0.0f }, mesh, hit));
	}


	TEST_CASE("箱を箱へ: 面と面は重なった面の中ほど、Y軸で45度回した箱は縦の辺の中ほどで止まる")
	{
		const WorldBox target = MakeBox();
		const core::Vector3 displacement{ 4.0f, 0.0f, 0.0f };
		SweepHit hit;

		// 右の面がx = -1に届くまで3m。重なる面はyが-0.5〜1
		REQUIRE(SweepBoxBox(MakeBoxAt(core::Vector3{ -5.0f, 0.5f, 0.0f }), displacement, target, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.75f));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -1.0f, 0.25f, 0.0f }, POINT_TOLERANCE));

		// 縦の辺は中心から√2前に出る。辺のうちyが1を超える所は面から外れる
		const core::Quaternion turned = Turn(core::Vector3::UP, 45.0f);
		REQUIRE(SweepBoxBox(MakeBoxAt(core::Vector3{ -5.0f, 0.5f, 0.0f }, core::Vector3::ONE, turned), displacement, target, hit));
		CHECK(hit.moveRatio == doctest::Approx((4.0f - std::sqrt(2.0f)) / 4.0f));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -1.0f, 0.25f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("箱を箱へ: Y軸で45度回した箱の縦の辺が、Z軸で45度回した箱の奥行きの辺に交わって止まる")
	{
		// 2本の辺はどちらも中心から√2出ている。中心の間が2√2になるまで進む
		const WorldBox target = MakeBox(Turn(core::Vector3::FORWARD, 45.0f));
		const WorldBox moving = MakeBoxAt(core::Vector3{ -5.0f, 0.0f, 0.0f }, core::Vector3::ONE, Turn(core::Vector3::UP, 45.0f));
		SweepHit hit;

		REQUIRE(SweepBoxBox(moving, core::Vector3{ 4.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == doctest::Approx((5.0f - 2.0f * std::sqrt(2.0f)) / 4.0f));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ -std::sqrt(2.0f), 0.0f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("箱を箱へ: 角を真下に向けて落とすと、角が上面に触れた所で止まる")
	{
		// 角(-1, -1, -1)の向きを真下へ回す。角は中心から√3下に出る
		const core::Vector3 corner = core::Normalize(core::Vector3{ -1.0f, -1.0f, -1.0f });
		const core::Vector3 down{ 0.0f, -1.0f, 0.0f };
		const core::Quaternion cornerDown = core::Quaternion::AngleAxis(core::Normalize(core::Cross(corner, down)), std::acos(core::Dot(corner, down)));
		const WorldBox moving = MakeBoxAt(core::Vector3{ 0.3f, 5.0f, 0.2f }, core::Vector3::ONE, cornerDown);
		SweepHit hit;

		REQUIRE(SweepBoxBox(moving, core::Vector3{ 0.0f, -4.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.moveRatio == doctest::Approx((4.0f - std::sqrt(3.0f)) / 4.0f));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.3f, 1.0f, 0.2f }, POINT_TOLERANCE));
	}


	TEST_CASE("箱を箱へ: 1mm上を通る移動、1mm届かない移動は外れ")
	{
		const WorldBox target = MakeBox();
		SweepHit hit;

		CHECK_FALSE(SweepBoxBox(MakeBoxAt(core::Vector3{ -5.0f, 2.001f, 0.0f }), core::Vector3{ 6.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepBoxBox(MakeBoxAt(core::Vector3{ -5.0f, 0.0f, 0.0f }), core::Vector3{ 2.999f, 0.0f, 0.0f }, target, hit));
	}


	TEST_CASE("箱を箱へ: 上面に載った箱は、横へ動かしても上へ離れても当たらない。押しつけると割合0")
	{
		// 底がちょうどy = 1の上面に触れている。横は床の中心へ向かう向きと離れる向き
		const WorldBox moving = MakeBoxAt(core::Vector3{ 0.5f, 1.5f, 0.0f }, core::Vector3::ONE * 0.5f);
		const WorldBox target = MakeBox();
		SweepHit hit;

		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ -1.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ 1.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ 0.0f, 1.0f, 0.0f }, target, hit));

		REQUIRE(SweepBoxBox(moving, core::Vector3{ 0.0f, -1.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));

		REQUIRE(SweepBoxBox(moving, core::Vector3{ 1.0f, -1.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
	}


	TEST_CASE("箱を箱へ: 並んだ2つの床の箱の継ぎ目をまたいでも当たらない")
	{
		// 2つの上面はどちらもy = 0で、動く箱の底と同じ高さ。
		// 右の床とは横に0.2m離れていて、近づく途中で右の床の角の高さを通る。
		const WorldBox leftFloor = MakeBoxAt(core::Vector3{ -1.0f, -1.0f, 0.0f });
		const WorldBox rightFloor = MakeBoxAt(core::Vector3{ 1.0f, -1.0f, 0.0f });
		const WorldBox moving = MakeBoxAt(core::Vector3{ -0.7f, 0.5f, 0.0f }, core::Vector3::ONE * 0.5f);
		const core::Vector3 displacement{ 1.0f, 0.0f, 0.0f };
		SweepHit hit;

		CHECK_FALSE(SweepBoxBox(moving, displacement, leftFloor, hit));
		CHECK_FALSE(SweepBoxBox(moving, displacement, rightFloor, hit));
	}


	TEST_CASE("箱を箱へ: 角の線だけで触れた箱は、どちらの面に沿って動かしても当たらず、角へ向かうと割合0")
	{
		const WorldBox moving = MakeBoxAt(core::Vector3{ 2.0f, 2.0f, 0.0f });
		const WorldBox target = MakeBox();
		SweepHit hit;

		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ -1.0f, 0.0f, 0.0f }, target, hit));
		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ 0.0f, -1.0f, 0.0f }, target, hit));

		REQUIRE(SweepBoxBox(moving, core::Vector3{ -1.0f, -1.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
	}


	TEST_CASE("箱を箱へ: 0.1mめり込んだ配置は、押し込むと割合0、抜ける向きは外れ。1度回しても、薄い箱でも同じ")
	{
		const WorldBox target = MakeBox();
		SweepHit hit;

		const WorldBox moving = MakeBoxAt(core::Vector3{ 1.4f, 0.0f, 0.0f }, core::Vector3::ONE * 0.5f);
		REQUIRE(SweepBoxBox(moving, core::Vector3{ -1.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 1.0f, 0.0f, 0.0f }));
		CHECK_FALSE(SweepBoxBox(moving, core::Vector3{ 1.0f, 0.0f, 0.0f }, target, hit));

		// 辺の外積の軸は長さ1にそろえないと、深さを面の法線と比べられない
		const WorldBox turned = MakeBoxAt(core::Vector3{ 1.4f, 0.0f, 0.0f }, core::Vector3::ONE * 0.5f, Turn(core::Vector3::FORWARD, 1.0f));
		REQUIRE(SweepBoxBox(turned, core::Vector3{ -1.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 1.0f, 0.0f, 0.0f }));

		// 厚み4cmの板。yの射影は相手の内側にあるが、深さは板の厚みではない
		const WorldBox plate = MakeBoxAt(core::Vector3{ -1.4f, 0.0f, 0.0f }, core::Vector3{ 0.5f, 0.02f, 0.5f });
		REQUIRE(SweepBoxBox(plate, core::Vector3{ 1.0f, 0.0f, 0.0f }, target, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("箱を箱へ: 大きい箱がめり込んだ配置は、接点が重なった面の中ほどで、2つの面の間の高さ")
	{
		// 大きい箱の底はy = 0.9、相手の上面はy = 1
		const WorldBox moving = MakeBoxAt(core::Vector3{ 0.0f, 1.4f, 0.0f }, core::Vector3{ 3.0f, 0.5f, 3.0f });
		SweepHit hit;

		REQUIRE(SweepBoxBox(moving, core::Vector3{ 0.0f, -1.0f, 0.0f }, MakeBox(), hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(IsNear(hit.position, core::Vector3{ 0.0f, 0.95f, 0.0f }, POINT_TOLERANCE));
	}


	TEST_CASE("箱をメッシュへ: 三角形2枚の床に落とすと床の高さで止まる。1mm上を通る移動は外れ")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		const WorldBox moving = MakeBoxAt(core::Vector3{ 0.3f, 2.0f, -0.5f }, core::Vector3::ONE * 0.5f);
		SweepHit hit;

		REQUIRE(SweepBoxMesh(moving, core::Vector3{ 0.0f, -3.0f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f));
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
		CHECK(hit.position.y == doctest::Approx(0.0f).epsilon(POINT_TOLERANCE));

		const WorldBox above = MakeBoxAt(core::Vector3{ -3.0f, 0.501f, 0.0f }, core::Vector3::ONE * 0.5f);
		CHECK_FALSE(SweepBoxMesh(above, core::Vector3{ 6.0f, 0.0f, 0.0f }, mesh, hit));
	}


	TEST_CASE("箱をメッシュへ: 格子の床に載ったまま、中の頂点の上を通って歩いても、回して歩いても当たらない。押しつけると割合0")
	{
		const MeshCollider grid = MakeGridFloorMesh();
		const WorldMesh mesh = ToWorld(grid);
		SweepHit hit;

		const core::Vector3 step{ 0.1f, 0.0f, 0.1f };
		for (const float degrees : { 0.0f, 30.0f }) {
			WorldBox box = MakeBoxAt(core::Vector3{ -1.5f, 0.3f, -1.5f }, core::Vector3::ONE * 0.3f, Turn(core::Vector3::UP, degrees));
			for (int frame = 0; frame < 30; ++frame) {
				CHECK_FALSE(SweepBoxMesh(box, step, mesh, hit));
				box.center += step;
			}
		}

		const WorldBox resting = MakeBoxAt(core::Vector3{ 0.0f, 0.3f, 0.0f }, core::Vector3::ONE * 0.3f);
		REQUIRE(SweepBoxMesh(resting, core::Vector3{ 0.1f, -0.1f, 0.0f }, mesh, hit));
		CHECK(hit.moveRatio == 0.0f);
		CHECK(IsNear(hit.normal, core::Vector3{ 0.0f, 1.0f, 0.0f }));
	}


	TEST_CASE("箱をメッシュへ: 床と壁の凹んだ角では、床に載ったまま壁に当たる")
	{
		const MeshCollider floorAndWall = MakeFloorAndWallMesh();
		SweepHit hit;

		// 箱の右の面がx = 2に着くまで、3m動くうちの1.5m
		REQUIRE(SweepBoxMesh(MakeBoxAt(core::Vector3{ 0.0f, 0.5f, 0.0f }, core::Vector3::ONE * 0.5f), core::Vector3{ 3.0f, 0.0f, 0.0f }, ToWorld(floorAndWall), hit));
		CHECK(hit.moveRatio == doctest::Approx(0.5f));
		CHECK(IsNear(hit.normal, core::Vector3{ -1.0f, 0.0f, 0.0f }));
	}


	TEST_CASE("メッシュをメッシュへ: 箱の形を床に落とすと、箱を落としたのと同じ割合と法線で止まる")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		const core::Vector3 center{ 0.3f, 2.0f, -0.5f };
		const core::Vector3 halfSize = core::Vector3::ONE * 0.5f;
		const core::Quaternion rotation = Turn(core::Vector3::RIGHT, 30.0f);
		const core::Vector3 displacement{ 0.2f, -3.0f, 0.1f };
		const MeshCollider boxMesh = MakeBoxMesh(center, halfSize, rotation);
		SweepHit boxHit;
		SweepHit meshHit;

		REQUIRE(SweepBoxMesh(MakeBoxAt(center, halfSize, rotation), displacement, mesh, boxHit));
		REQUIRE(SweepMeshMesh(ToWorld(boxMesh), displacement, mesh, meshHit));
		CHECK(meshHit.moveRatio == doctest::Approx(boxHit.moveRatio));
		CHECK(IsNear(meshHit.normal, boxHit.normal));
	}


	TEST_CASE("メッシュをメッシュへ: 箱の形を格子の床に載せたまま歩いても当たらない。同じ平面の三角形は、面の中でぶつかる向きに滑らせても当たらない")
	{
		const MeshCollider grid = MakeGridFloorMesh();
		const WorldMesh mesh = ToWorld(grid);
		SweepHit hit;

		const core::Vector3 step{ 0.1f, 0.0f, 0.1f };
		core::Vector3 center{ -1.5f, 0.3f, -1.5f };
		for (int frame = 0; frame < 30; ++frame) {
			const MeshCollider boxMesh = MakeBoxMesh(center, core::Vector3::ONE * 0.3f);
			CHECK_FALSE(SweepMeshMesh(ToWorld(boxMesh), step, mesh, hit));
			center += step;
		}

		// 床の上を滑る底の面と、区別がつかないため
		const std::array<core::Vector3, 3> movingVertices = { core::Vector3{ -2.0f, 0.0f, 0.0f }, core::Vector3{ -1.0f, 0.0f, 0.0f }, core::Vector3{ -2.0f, 1.0f, 0.0f } };
		const std::array<core::Vector3, 3> targetVertices = { core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 1.0f, 0.0f } };
		const std::array<std::uint32_t, 3> indices = { 0, 1, 2 };
		const MeshCollider moving = MakeMesh(movingVertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		const MeshCollider target = MakeMesh(targetVertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		CHECK_FALSE(SweepMeshMesh(ToWorld(moving), core::Vector3{ 2.0f, 0.0f, 0.0f }, ToWorld(target), hit));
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
				collider.position = Point(3.0f);
				collider.rotation = Rotation();
				collider.radius = Range(0.2f, 1.0f);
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

		WorldBox Shift(WorldBox box, const core::Vector3& offset)
		{
			box.center += offset;
			return box;
		}

		core::Vector3 Center(const WorldSphere& sphere) { return sphere.center; }
		core::Vector3 Center(const WorldCapsule& capsule) { return (capsule.pointA + capsule.pointB) * 0.5f; }
		core::Vector3 Center(const WorldBox& box) { return box.center; }

		bool Overlap(const WorldSphere& a, const WorldSphere& b) { return OverlapSphereSphere(a, b); }
		bool Overlap(const WorldSphere& a, const WorldCapsule& b) { return OverlapSphereCapsule(a, b); }
		bool Overlap(const WorldSphere& a, const WorldBox& b) { return OverlapSphereBox(a, b); }
		bool Overlap(const WorldCapsule& a, const WorldCapsule& b) { return OverlapCapsuleCapsule(a, b); }
		bool Overlap(const WorldCapsule& a, const WorldBox& b) { return OverlapCapsuleBox(a, b); }
		bool Overlap(const WorldBox& a, const WorldBox& b) { return OverlapBoxBox(a, b); }

		bool Sweep(const WorldSphere& a, const core::Vector3& displacement, const WorldSphere& b, SweepHit& hit) { return SweepSphereSphere(a, displacement, b, hit); }
		bool Sweep(const WorldSphere& a, const core::Vector3& displacement, const WorldCapsule& b, SweepHit& hit) { return SweepSphereCapsule(a, displacement, b, hit); }
		bool Sweep(const WorldSphere& a, const core::Vector3& displacement, const WorldBox& b, SweepHit& hit) { return SweepSphereBox(a, displacement, b, hit); }
		bool Sweep(const WorldCapsule& a, const core::Vector3& displacement, const WorldCapsule& b, SweepHit& hit) { return SweepCapsuleCapsule(a, displacement, b, hit); }
		bool Sweep(const WorldCapsule& a, const core::Vector3& displacement, const WorldBox& b, SweepHit& hit) { return SweepCapsuleBox(a, displacement, b, hit); }
		bool Sweep(const WorldBox& a, const core::Vector3& displacement, const WorldBox& b, SweepHit& hit) { return SweepBoxBox(a, displacement, b, hit); }
		bool Sweep(const WorldSphere& a, const core::Vector3& displacement, const WorldMesh& b, SweepHit& hit) { return SweepSphereMesh(a, displacement, b, hit); }
		bool Sweep(const WorldCapsule& a, const core::Vector3& displacement, const WorldMesh& b, SweepHit& hit) { return SweepCapsuleMesh(a, displacement, b, hit); }
		bool Sweep(const WorldBox& a, const core::Vector3& displacement, const WorldMesh& b, SweepHit& hit) { return SweepBoxMesh(a, displacement, b, hit); }

		// 表面どうしの隙間(負ならめり込み)
		float Gap(const WorldSphere& a, const WorldSphere& b)
		{
			return core::Distance(a.center, b.center) - a.radius - b.radius;
		}

		float Gap(const WorldSphere& a, const WorldCapsule& b)
		{
			return core::Distance(a.center, FindNearestPointOnSegment(a.center, b.pointA, b.pointB)) - a.radius - b.radius;
		}

		float Gap(const WorldSphere& a, const WorldBox& b)
		{
			return core::Distance(a.center, FindNearestPointOnBox(a.center, b)) - a.radius;
		}

		float Gap(const WorldCapsule& a, const WorldCapsule& b)
		{
			const NearestPoints points = FindNearestPointsBetweenSegments(a.pointA, a.pointB, b.pointA, b.pointB);
			return core::Distance(points.pointA, points.pointB) - a.radius - b.radius;
		}

		float Gap(const WorldCapsule& a, const WorldBox& b)
		{
			const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(a.pointA, a.pointB, b);
			return core::Distance(points.pointA, points.pointB) - a.radius;
		}

		// 箱の12本の辺のうち、相手の箱にいちばん近い辺との距離
		float DistanceFromEdges(const WorldBox& box, const WorldBox& other)
		{
			const core::Vector3 halfAxes[3] = { box.axisX * box.halfSize.x, box.axisY * box.halfSize.y, box.axisZ * box.halfSize.z };
			float nearest = std::numeric_limits<float>::max();
			for (int along = 0; along < 3; ++along) {
				const core::Vector3& sideA = halfAxes[(along + 1) % 3];
				const core::Vector3& sideB = halfAxes[(along + 2) % 3];
				for (const float signA : { -1.0f, 1.0f }) {
					for (const float signB : { -1.0f, 1.0f }) {
						const core::Vector3 middle = box.center + sideA * signA + sideB * signB;
						const NearestPoints points = FindNearestPointsBetweenSegmentAndBox(middle - halfAxes[along], middle + halfAxes[along], other);
						nearest = std::min(nearest, core::Distance(points.pointA, points.pointB));
					}
				}
			}
			return nearest;
		}

		/**
		 * @details 離れていれば、どちらかの辺が関わる最近点の距離。
		 * 重なっていれば、15本の軸のうちいちばん浅い重なりを負で返す。
		 * 軸ごとの深さは、箱の中心と3辺の長さから出す(分離軸の実装とは別の式で確かめるため)。
		 */
		float Gap(const WorldBox& a, const WorldBox& b)
		{
			const float distance = std::min(DistanceFromEdges(a, b), DistanceFromEdges(b, a));
			if (distance > 0.0f) return distance;

			const core::Vector3 halfAxesA[3] = { a.axisX * a.halfSize.x, a.axisY * a.halfSize.y, a.axisZ * a.halfSize.z };
			const core::Vector3 halfAxesB[3] = { b.axisX * b.halfSize.x, b.axisY * b.halfSize.y, b.axisZ * b.halfSize.z };
			float shallowest = std::numeric_limits<float>::max();
			const auto measure = [&](const core::Vector3& direction) {
				if (core::LengthSquared(direction) < 1.0e-6f) return;
				const core::Vector3 axis = core::Normalize(direction);
				float radiusSum = 0.0f;
				for (int index = 0; index < 3; ++index) {
					radiusSum += std::abs(core::Dot(halfAxesA[index], axis)) + std::abs(core::Dot(halfAxesB[index], axis));
				}
				shallowest = std::min(shallowest, radiusSum - std::abs(core::Dot(b.center - a.center, axis)));
			};
			const core::Vector3 axesA[3] = { a.axisX, a.axisY, a.axisZ };
			const core::Vector3 axesB[3] = { b.axisX, b.axisY, b.axisZ };
			for (int indexA = 0; indexA < 3; ++indexA) {
				measure(axesA[indexA]);
				measure(axesB[indexA]);
				for (int indexB = 0; indexB < 3; ++indexB) {
					measure(core::Cross(axesA[indexA], axesB[indexB]));
				}
			}
			return -shallowest;
		}

		// 点から箱の表面までの距離。中にあっても外にあっても正
		float DistanceToSurface(const core::Vector3& point, const WorldBox& box)
		{
			const core::Vector3 offset = point - box.center;
			const core::Vector3 beyond{
				std::abs(core::Dot(offset, box.axisX)) - box.halfSize.x,
				std::abs(core::Dot(offset, box.axisY)) - box.halfSize.y,
				std::abs(core::Dot(offset, box.axisZ)) - box.halfSize.z,
			};
			const core::Vector3 outside{ std::max(beyond.x, 0.0f), std::max(beyond.y, 0.0f), std::max(beyond.z, 0.0f) };
			if (core::LengthSquared(outside) > 0.0f) return core::Length(outside);
			return -std::max({ beyond.x, beyond.y, beyond.z });
		}

		struct CrossCheckCount
		{
			int hits = 0;
			int misses = 0;
			int mismatches = 0;
		};

		/**
		 * @details 当たりなら、止まった位置の隙間が0以上CONTACT_TOLERANCE以内。
		 * 外れなら、道筋を32等分したどの位置でも重ならない。始めから重なっている配置は数えない。
		 */
		template <typename TMoving, typename TTarget, typename TMakeMoving, typename TMakeTarget>
		CrossCheckCount CrossCheck(TMakeMoving&& makeMoving, TMakeTarget&& makeTarget, RandomPlacement& random)
		{
			// 最近点の距離はfloatなので、少し誤差を見込む
			constexpr float GAP_ERROR = 1.0e-5f;
			constexpr int PLACEMENTS = 1000;
			constexpr int PATH_DIVISIONS = 32;

			CrossCheckCount count;
			for (int placement = 0; placement < PLACEMENTS; ++placement) {
				// だいたい相手のほうへ動かす。
				// 長さと向きをばらして、届く・届かない・かすめるを混ぜる。
				const TMoving moving = makeMoving();
				const TTarget target = makeTarget();
				const core::Vector3 displacement = (Center(target) - Center(moving)) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
				if (Overlap(moving, target)) continue;

				SweepHit hit;
				if (Sweep(moving, displacement, target, hit)) {
					++count.hits;
					const float gap = Gap(Shift(moving, displacement * hit.moveRatio), target);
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

		SUBCASE("球と球")
		{
			const CrossCheckCount count = CrossCheck<WorldSphere, WorldSphere>([&] { return random.Sphere(); }, [&] { return random.Sphere(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("球とカプセル")
		{
			const CrossCheckCount count = CrossCheck<WorldSphere, WorldCapsule>([&] { return random.Sphere(); }, [&] { return random.Capsule(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("球と箱")
		{
			const CrossCheckCount count = CrossCheck<WorldSphere, WorldBox>([&] { return random.Sphere(); }, [&] { return random.Box(); }, random);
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
		SUBCASE("箱と箱")
		{
			const CrossCheckCount count = CrossCheck<WorldBox, WorldBox>([&] { return random.Box(); }, [&] { return random.Box(); }, random);
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
	}


	TEST_CASE("突き合わせ: 乱数の1000配置で、箱の形のメッシュへのスイープが、箱へのスイープと同じ答えになる")
	{
		// 法線は止まった位置の少しの違いでずれるので、少し広く見る
		constexpr float GAP_ERROR = 1.0e-5f;
		constexpr float NORMAL_TOLERANCE = 1.0e-2f;
		constexpr int PLACEMENTS = 1000;
		RandomPlacement random;

		const auto compare = [&](auto makeMoving) {
			CrossCheckCount count;
			for (int placement = 0; placement < PLACEMENTS; ++placement) {
				const auto moving = makeMoving();
				const core::Vector3 center = random.Point(3.0f);
				const core::Quaternion rotation = random.Rotation();
				const core::Vector3 halfSize{ random.Range(0.1f, 2.0f), random.Range(0.1f, 2.0f), random.Range(0.1f, 2.0f) };
				const WorldBox box = MakeBoxAt(center, halfSize, rotation);
				const MeshCollider boxMesh = MakeBoxMesh(center, halfSize, rotation);
				const core::Vector3 displacement = (center - Center(moving)) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
				if (Overlap(moving, box)) continue;

				SweepHit boxHit;
				SweepHit meshHit;
				const bool isBoxHit = Sweep(moving, displacement, box, boxHit);
				const bool isMeshHit = Sweep(moving, displacement, ToWorld(boxMesh), meshHit);
				if (isBoxHit != isMeshHit) {
					++count.mismatches;
					continue;
				}
				if (isMeshHit == false) {
					++count.misses;
					continue;
				}

				++count.hits;
				const float gap = Gap(Shift(moving, displacement * meshHit.moveRatio), box);
				if (gap < -GAP_ERROR || CONTACT_TOLERANCE + GAP_ERROR < gap) ++count.mismatches;
				else if (IsNear(meshHit.normal, boxHit.normal, NORMAL_TOLERANCE) == false) ++count.mismatches;
			}
			return count;
		};

		SUBCASE("球")
		{
			const CrossCheckCount count = compare([&] { return random.Sphere(); });
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("カプセル")
		{
			const CrossCheckCount count = compare([&] { return random.Capsule(); });
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
		SUBCASE("箱")
		{
			const CrossCheckCount count = compare([&] { return random.Box(); });
			CHECK(count.mismatches == 0);
			CHECK(count.hits > 100);
			CHECK(count.misses > 100);
		}
	}


	TEST_CASE("突き合わせ: 乱数の1000配置で、箱の形のメッシュどうしのスイープが、箱どうしと同じ答えになり、接点が両方の表面にある")
	{
		constexpr float GAP_ERROR = 1.0e-5f;
		constexpr float NORMAL_TOLERANCE = 1.0e-2f;
		constexpr float SURFACE_ERROR = CONTACT_TOLERANCE + 1.0e-5f;
		constexpr int PLACEMENTS = 1000;
		RandomPlacement random;

		struct Placement
		{
			WorldBox     box;
			MeshCollider mesh;
		};
		const auto place = [&] {
			const core::Vector3 center = random.Point(3.0f);
			const core::Quaternion rotation = random.Rotation();
			const core::Vector3 halfSize{ random.Range(0.1f, 2.0f), random.Range(0.1f, 2.0f), random.Range(0.1f, 2.0f) };
			return Placement{ MakeBoxAt(center, halfSize, rotation), MakeBoxMesh(center, halfSize, rotation) };
		};

		CrossCheckCount count;
		for (int placement = 0; placement < PLACEMENTS; ++placement) {
			const Placement moving = place();
			const Placement target = place();
			const core::Vector3 displacement = (target.box.center - moving.box.center) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
			if (OverlapBoxBox(moving.box, target.box)) continue;

			SweepHit boxHit;
			SweepHit meshHit;
			const bool isBoxHit = SweepBoxBox(moving.box, displacement, target.box, boxHit);
			const bool isMeshHit = SweepMeshMesh(ToWorld(moving.mesh), displacement, ToWorld(target.mesh), meshHit);
			if (isBoxHit != isMeshHit) {
				++count.mismatches;
				continue;
			}
			if (isMeshHit == false) {
				++count.misses;
				continue;
			}

			++count.hits;
			const WorldBox moved = Shift(moving.box, displacement * meshHit.moveRatio);
			const float gap = Gap(moved, target.box);
			if (gap < -GAP_ERROR || CONTACT_TOLERANCE + GAP_ERROR < gap) ++count.mismatches;
			else if (IsNear(meshHit.normal, boxHit.normal, NORMAL_TOLERANCE) == false) ++count.mismatches;
			else if (DistanceToSurface(meshHit.position, moved) > SURFACE_ERROR || DistanceToSurface(meshHit.position, target.box) > SURFACE_ERROR) ++count.mismatches;
		}

		CHECK(count.mismatches == 0);
		CHECK(count.hits > 100);
		CHECK(count.misses > 100);
	}


	TEST_CASE("箱を箱へ: 乱数の1000配置で、当たった位置の接点が両方の箱の表面にある")
	{
		// 接点は表面からCONTACT_TOLERANCEの幅で集めた頂点から出すので、その幅まで離れてよい
		constexpr float SURFACE_ERROR = CONTACT_TOLERANCE + 1.0e-5f;
		constexpr int PLACEMENTS = 1000;

		RandomPlacement random;
		int hits = 0;
		int mismatches = 0;
		for (int placement = 0; placement < PLACEMENTS; ++placement) {
			const WorldBox moving = random.Box();
			const WorldBox target = random.Box();
			const core::Vector3 displacement = (target.center - moving.center) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
			if (OverlapBoxBox(moving, target)) continue;

			SweepHit hit;
			if (SweepBoxBox(moving, displacement, target, hit) == false) continue;

			++hits;
			const WorldBox moved = Shift(moving, displacement * hit.moveRatio);
			if (DistanceToSurface(hit.position, moved) > SURFACE_ERROR || DistanceToSurface(hit.position, target) > SURFACE_ERROR) ++mismatches;
		}

		CHECK(mismatches == 0);
		CHECK(hits > 100);
	}


	TEST_CASE("保守的前進: 球どうしを解いた答えが、解析解より手前で、隙間がCONTACT_TOLERANCE以内")
	{
		// 解析解の割合もfloatで出すので、少し誤差を見込む
		constexpr float MOVE_RATIO_ERROR = 1.0e-5f;
		constexpr float GAP_ERROR        = 1.0e-5f;
		constexpr int PLACEMENTS = 1000;

		RandomPlacement random;
		int hits = 0;
		int mismatches = 0;
		int maxIterations = 0;
		for (int placement = 0; placement < PLACEMENTS; ++placement) {
			const WorldSphere moving = random.Sphere();
			const WorldSphere target = random.Sphere();
			const core::Vector3 displacement = (target.center - moving.center) * random.Range(0.3f, 1.5f) + random.Point(1.0f);
			if (OverlapSphereSphere(moving, target)) continue;

			// 最近点を求めた回数が、回った回数になる
			int iterations = 0;
			const auto nearestPointsAt = [&](const core::Vector3& offset) {
				++iterations;
				return NearestPoints{ moving.center + offset, target.center };
			};
			AdvanceResult advanced;
			const bool isAdvancedHit = AdvanceConservatively(displacement, moving.radius + target.radius, nearestPointsAt, advanced);
			maxIterations = std::max(maxIterations, iterations);

			SweepHit analytic;
			const bool isAnalyticHit = SweepSphereSphere(moving, displacement, target, analytic);
			if (isAnalyticHit) ++hits;

			// 解析解で当たるのに外す、または解析解より先へ進むのは誤り。
			// 解析解で外れても、隙間CONTACT_TOLERANCE以内をかすめれば当たりになってよい。
			if (isAnalyticHit && isAdvancedHit == false) {
				++mismatches;
				continue;
			}
			if (isAdvancedHit == false) continue;
			if (isAnalyticHit && analytic.moveRatio + MOVE_RATIO_ERROR < advanced.moveRatio) ++mismatches;

			const float gap = Gap(Shift(moving, displacement * advanced.moveRatio), target);
			if (gap < -GAP_ERROR || CONTACT_TOLERANCE + GAP_ERROR < gap) ++mismatches;
		}

		MESSAGE("保守的前進の最大の回数: " << maxIterations);
		CHECK(mismatches == 0);
		CHECK(hits > 100);
	}


	// ふだんは回さない。測るときは -tc="時間*" --no-skip で回す
	TEST_CASE("時間: 三角形100枚どうしのスイープ1回" * doctest::skip())
	{
		// 全部の組が範囲の絞り込みを抜ける、いちばん重い配置。
		// 1cmおきに重ねた100枚の三角形を、同じ形の上から落とす。
		constexpr int LAYERS = 100;
		constexpr int REPEATS = 20;
		std::vector<core::Vector3> vertices;
		std::vector<std::uint32_t> indices;
		for (int layer = 0; layer < LAYERS; ++layer) {
			const float height = static_cast<float>(layer) * 0.01f;
			const std::uint32_t first = static_cast<std::uint32_t>(vertices.size());
			vertices.insert(vertices.end(), { core::Vector3{ -2.0f, height, -2.0f }, core::Vector3{ 2.0f, height, -2.0f }, core::Vector3{ 0.0f, height, 2.0f } });
			indices.insert(indices.end(), { first, first + 1, first + 2 });
		}
		const MeshCollider target = MakeMesh(vertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		const MeshCollider moving = MakeMesh(vertices, indices, core::Vector3{ 0.0f, 2.0f, 0.0f }, core::Quaternion::IDENTITY, core::Vector3::ONE);

		SweepHit hit;
		int hitCount = 0;
		const auto start = std::chrono::steady_clock::now();
		for (int repeat = 0; repeat < REPEATS; ++repeat) {
			if (SweepMeshMesh(ToWorld(moving), core::Vector3{ 0.0f, -2.0f, 0.0f }, ToWorld(target), hit)) ++hitCount;
		}
		const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
		MESSAGE("1回 " << elapsed.count() / REPEATS << " ms");

		// 動く側のいちばん下(y = 2)が、相手のいちばん上(y = 0.99)に着く
		CHECK(hitCount == REPEATS);
		CHECK(hit.moveRatio == doctest::Approx(0.505f));
	}
} // namespace fangEngine::test
