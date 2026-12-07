/**
 * @file OverlapTest.cpp
 * @brief 重なりの10本のテスト
 * @details どの組も、当たる配置、1mm離した配置、回すと初めて届く配置を見る。
 * 球どうしは回しても形が変わらないため、回す配置を見ない。
 */
#include <array>
#include <cmath>
#include <cstdint>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Collision/Overlap.h"
#include "Physics/Shape/Collider.h"
#include "Physics/TestMesh.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		// 半径0.5m、全高2mのカプセル。回さなければ芯はY軸に沿う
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

		// 回さなければ1辺2m
		WorldBox MakeBoxAt(const core::Vector3& center, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
		{
			BoxCollider collider;
			collider.position = center;
			collider.rotation = rotation;
			collider.halfSize = core::Vector3::ONE;
			return ToWorld(collider);
		}

		core::Quaternion Turn(const core::Vector3& axis, float degrees)
		{
			return core::Quaternion::AngleAxis(axis, core::DegreesToRadians(degrees));
		}
	}


	TEST_CASE("球と球: 半径の和より近ければ当たり、1mm離すと当たらない")
	{
		const WorldSphere sphere{ core::Vector3::ZERO, 0.5f };
		CHECK(OverlapSphereSphere(sphere, WorldSphere{ core::Vector3{ 0.0f, 0.799f, 0.0f }, 0.3f }));
		CHECK(OverlapSphereSphere(sphere, WorldSphere{ core::Vector3{ 0.3f, 0.0f, 0.3f }, 0.3f }));
		CHECK_FALSE(OverlapSphereSphere(sphere, WorldSphere{ core::Vector3{ 0.0f, 0.801f, 0.0f }, 0.3f }));
	}


	TEST_CASE("球とカプセル: 半径の和より近ければ当たり、1mm離すと当たらない")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		CHECK(OverlapSphereCapsule(WorldSphere{ core::Vector3{ 0.999f, 0.0f, 0.0f }, 0.5f }, capsule));
		CHECK(OverlapSphereCapsule(WorldSphere{ core::Vector3{ 0.0f, 1.499f, 0.0f }, 0.5f }, capsule));
		CHECK_FALSE(OverlapSphereCapsule(WorldSphere{ core::Vector3{ 1.001f, 0.0f, 0.0f }, 0.5f }, capsule));
		CHECK_FALSE(OverlapSphereCapsule(WorldSphere{ core::Vector3{ 0.0f, 1.501f, 0.0f }, 0.5f }, capsule));
	}


	TEST_CASE("球とカプセル: 立てると届かず、Z軸で90度倒すと端が届く")
	{
		const WorldSphere sphere{ core::Vector3{ 1.4f, 0.0f, 0.0f }, 0.5f };
		CHECK_FALSE(OverlapSphereCapsule(sphere, MakeCapsule(core::Vector3::ZERO)));
		CHECK(OverlapSphereCapsule(sphere, MakeCapsule(core::Vector3::ZERO, Turn(core::Vector3::FORWARD, 90.0f))));
	}


	TEST_CASE("球と箱: 面まで半径より近ければ当たり、1mm離すと当たらない。中に入れば当たり")
	{
		const WorldBox box = MakeBox();
		CHECK(OverlapSphereBox(WorldSphere{ core::Vector3{ 1.499f, 0.0f, 0.0f }, 0.5f }, box));
		CHECK(OverlapSphereBox(WorldSphere{ core::Vector3::ZERO, 0.5f }, box));
		CHECK_FALSE(OverlapSphereBox(WorldSphere{ core::Vector3{ 1.501f, 0.0f, 0.0f }, 0.5f }, box));

		// 角(1, 1, 1)までの距離は√3 × 0.2 ≒ 0.346
		CHECK(OverlapSphereBox(WorldSphere{ core::Vector3{ 1.2f, 1.2f, 1.2f }, 0.347f }, box));
		CHECK_FALSE(OverlapSphereBox(WorldSphere{ core::Vector3{ 1.2f, 1.2f, 1.2f }, 0.345f }, box));
	}


	TEST_CASE("球と箱: 回さない箱には届かず、Y軸で45度回すと角が届く")
	{
		// 回した箱の角はx = √2 ≒ 1.414まで出る
		const WorldSphere sphere{ core::Vector3{ 1.8f, 0.0f, 0.0f }, 0.5f };
		CHECK_FALSE(OverlapSphereBox(sphere, MakeBox()));
		CHECK(OverlapSphereBox(sphere, MakeBox(Turn(core::Vector3::UP, 45.0f))));
	}


	TEST_CASE("球とメッシュ: 三角形2枚の床に半径より近ければ当たり、1mm離すと当たらない。継ぎ目の上も、床の下からも同じ")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		CHECK(OverlapSphereMesh(WorldSphere{ core::Vector3{ 0.3f, 0.499f, -0.5f }, 0.5f }, mesh));
		CHECK_FALSE(OverlapSphereMesh(WorldSphere{ core::Vector3{ 0.3f, 0.501f, -0.5f }, 0.5f }, mesh));

		// 継ぎ目はx = zの対角線
		CHECK(OverlapSphereMesh(WorldSphere{ core::Vector3{ 0.3f, 0.499f, 0.3f }, 0.5f }, mesh));
		CHECK_FALSE(OverlapSphereMesh(WorldSphere{ core::Vector3{ 0.3f, 0.501f, 0.3f }, 0.5f }, mesh));
		CHECK(OverlapSphereMesh(WorldSphere{ core::Vector3{ 0.3f, -0.499f, 0.3f }, 0.5f }, mesh));
	}


	TEST_CASE("球とメッシュ: 箱の形のメッシュには箱と同じく面と角で当たり、中に入りきると当たらない")
	{
		const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO);
		const WorldMesh mesh = ToWorld(boxMesh);
		CHECK(OverlapSphereMesh(WorldSphere{ core::Vector3{ 1.499f, 0.0f, 0.0f }, 0.5f }, mesh));
		CHECK_FALSE(OverlapSphereMesh(WorldSphere{ core::Vector3{ 1.501f, 0.0f, 0.0f }, 0.5f }, mesh));
		CHECK(OverlapSphereMesh(WorldSphere{ core::Vector3{ 1.2f, 1.2f, 1.2f }, 0.347f }, mesh));
		CHECK_FALSE(OverlapSphereMesh(WorldSphere{ core::Vector3{ 1.2f, 1.2f, 1.2f }, 0.345f }, mesh));

		// メッシュは面だけで中身がない
		CHECK_FALSE(OverlapSphereMesh(WorldSphere{ core::Vector3::ZERO, 0.5f }, mesh));
	}


	TEST_CASE("球とメッシュ: 回さない箱の形には届かず、Y軸で45度回すと角が届く")
	{
		const WorldSphere sphere{ core::Vector3{ 1.8f, 0.0f, 0.0f }, 0.5f };
		const MeshCollider straight = MakeBoxMesh(core::Vector3::ZERO);
		const MeshCollider turned = MakeBoxMesh(core::Vector3::ZERO, core::Vector3::ONE, Turn(core::Vector3::UP, 45.0f));
		CHECK_FALSE(OverlapSphereMesh(sphere, ToWorld(straight)));
		CHECK(OverlapSphereMesh(sphere, ToWorld(turned)));
	}


	TEST_CASE("カプセルとカプセル: 半径の和より近ければ当たり、1mm離すと当たらない")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		CHECK(OverlapCapsuleCapsule(capsule, MakeCapsule(core::Vector3{ 0.999f, 0.0f, 0.0f })));
		CHECK(OverlapCapsuleCapsule(capsule, MakeCapsule(core::Vector3{ 0.0f, 1.999f, 0.0f })));
		CHECK_FALSE(OverlapCapsuleCapsule(capsule, MakeCapsule(core::Vector3{ 1.001f, 0.0f, 0.0f })));
		CHECK_FALSE(OverlapCapsuleCapsule(capsule, MakeCapsule(core::Vector3{ 0.0f, 2.001f, 0.0f })));
	}


	TEST_CASE("カプセルとカプセル: 立てると届かず、X軸で90度倒すと端が届く")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3::ZERO);
		const core::Vector3 center{ 0.0f, 0.0f, 1.4f };
		CHECK_FALSE(OverlapCapsuleCapsule(capsule, MakeCapsule(center)));
		CHECK(OverlapCapsuleCapsule(capsule, MakeCapsule(center, Turn(core::Vector3::RIGHT, 90.0f))));
	}


	TEST_CASE("カプセルと箱: 面まで半径より近ければ当たり、1mm離すと当たらない。貫けば当たり")
	{
		const WorldBox box = MakeBox();
		CHECK(OverlapCapsuleBox(MakeCapsule(core::Vector3{ 1.499f, 0.0f, 0.0f }), box));
		CHECK(OverlapCapsuleBox(MakeCapsule(core::Vector3{ 0.0f, 1.999f, 0.0f }), box));
		CHECK(OverlapCapsuleBox(MakeCapsule(core::Vector3::ZERO), box));
		CHECK_FALSE(OverlapCapsuleBox(MakeCapsule(core::Vector3{ 1.501f, 0.0f, 0.0f }), box));
		CHECK_FALSE(OverlapCapsuleBox(MakeCapsule(core::Vector3{ 0.0f, 2.001f, 0.0f }), box));
	}


	TEST_CASE("カプセルと箱: 回さない箱には届かず、Y軸で45度回すと角が届く")
	{
		// 回した箱の角はx = √2 ≒ 1.414まで出る
		const WorldCapsule capsule = MakeCapsule(core::Vector3{ 1.8f, 0.0f, 0.0f });
		CHECK_FALSE(OverlapCapsuleBox(capsule, MakeBox()));
		CHECK(OverlapCapsuleBox(capsule, MakeBox(Turn(core::Vector3::UP, 45.0f))));
	}


	TEST_CASE("カプセルとメッシュ: 三角形2枚の床に半径より近ければ当たり、1mm離すと当たらない。貫けば当たり")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		CHECK(OverlapCapsuleMesh(MakeCapsule(core::Vector3{ 0.3f, 0.999f, 0.3f }), mesh));
		CHECK_FALSE(OverlapCapsuleMesh(MakeCapsule(core::Vector3{ 0.3f, 1.001f, 0.3f }), mesh));
		CHECK(OverlapCapsuleMesh(MakeCapsule(core::Vector3{ 0.3f, 0.0f, 0.3f }), mesh));

		// 寝かせると、側面が床に近づく
		const core::Quaternion lying = Turn(core::Vector3::FORWARD, 90.0f);
		CHECK(OverlapCapsuleMesh(MakeCapsule(core::Vector3{ 0.3f, 0.499f, 0.3f }, lying), mesh));
		CHECK_FALSE(OverlapCapsuleMesh(MakeCapsule(core::Vector3{ 0.3f, 0.501f, 0.3f }, lying), mesh));
	}


	TEST_CASE("カプセルとメッシュ: 回さない箱の形には届かず、Y軸で45度回すと角が届く。中に入りきると当たらない")
	{
		const WorldCapsule capsule = MakeCapsule(core::Vector3{ 1.8f, 0.0f, 0.0f });
		const MeshCollider straight = MakeBoxMesh(core::Vector3::ZERO);
		const MeshCollider turned = MakeBoxMesh(core::Vector3::ZERO, core::Vector3::ONE, Turn(core::Vector3::UP, 45.0f));
		CHECK_FALSE(OverlapCapsuleMesh(capsule, ToWorld(straight)));
		CHECK(OverlapCapsuleMesh(capsule, ToWorld(turned)));

		const MeshCollider large = MakeBoxMesh(core::Vector3::ZERO, core::Vector3{ 2.0f, 2.0f, 2.0f });
		CHECK_FALSE(OverlapCapsuleMesh(MakeCapsule(core::Vector3::ZERO), ToWorld(large)));
	}


	TEST_CASE("箱と箱: 面どうしが届けば当たり、1mm離すと当たらない。中に入れば当たり")
	{
		const WorldBox box = MakeBox();
		CHECK(OverlapBoxBox(MakeBoxAt(core::Vector3{ 1.999f, 0.0f, 0.0f }), box));
		CHECK(OverlapBoxBox(MakeBoxAt(core::Vector3{ 0.5f, 1.999f, -0.5f }), box));
		CHECK(OverlapBoxBox(MakeBoxAt(core::Vector3{ 0.1f, 0.0f, 0.0f }), box));
		CHECK_FALSE(OverlapBoxBox(MakeBoxAt(core::Vector3{ 2.001f, 0.0f, 0.0f }), box));
		CHECK_FALSE(OverlapBoxBox(MakeBoxAt(core::Vector3{ 0.5f, 2.001f, -0.5f }), box));
	}


	TEST_CASE("箱と箱: 回さない箱には届かず、Z軸で45度回すと角が届く")
	{
		// 回した箱の角は中心から√2 ≒ 1.414まで出る
		const WorldBox box = MakeBox();
		CHECK_FALSE(OverlapBoxBox(MakeBoxAt(core::Vector3{ 2.4f, 0.0f, 0.0f }), box));
		CHECK(OverlapBoxBox(MakeBoxAt(core::Vector3{ 2.4f, 0.0f, 0.0f }, Turn(core::Vector3::FORWARD, 45.0f)), box));
	}


	TEST_CASE("箱と箱: Y軸で45度回した箱の縦の辺と、Z軸で45度回した箱の奥行きの辺は、2√2で触れる")
	{
		// 2本の辺はどちらも中心から√2出ていて、向きが直交する。
		// 面の法線では離れて見えないので、辺の外積の軸で初めて分かれる。
		const WorldBox box = MakeBox(Turn(core::Vector3::FORWARD, 45.0f));
		const core::Quaternion turned = Turn(core::Vector3::UP, 45.0f);
		const float touching = 2.0f * std::sqrt(2.0f);
		CHECK(OverlapBoxBox(MakeBoxAt(core::Vector3{ touching - 0.001f, 0.0f, 0.0f }, turned), box));
		CHECK_FALSE(OverlapBoxBox(MakeBoxAt(core::Vector3{ touching + 0.001f, 0.0f, 0.0f }, turned), box));
	}


	TEST_CASE("箱とメッシュ: 三角形2枚の床に届けば当たり、1mm離すと当たらない。床の下からも同じ")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		CHECK(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 0.3f, 0.999f, -0.5f }), mesh));
		CHECK_FALSE(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 0.3f, 1.001f, -0.5f }), mesh));
		CHECK(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 0.3f, -0.999f, -0.5f }), mesh));
	}


	TEST_CASE("箱とメッシュ: 箱の形のメッシュには面で当たり、中に入りきると当たらない。回さない箱には届かず、Z軸で45度回すと角が届く")
	{
		const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO);
		const WorldMesh mesh = ToWorld(boxMesh);
		CHECK(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 1.999f, 0.0f, 0.0f }), mesh));
		CHECK_FALSE(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 2.001f, 0.0f, 0.0f }), mesh));

		const MeshCollider large = MakeBoxMesh(core::Vector3::ZERO, core::Vector3{ 2.0f, 2.0f, 2.0f });
		CHECK_FALSE(OverlapBoxMesh(MakeBox(), ToWorld(large)));

		CHECK_FALSE(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 2.4f, 0.0f, 0.0f }), mesh));
		CHECK(OverlapBoxMesh(MakeBoxAt(core::Vector3{ 2.4f, 0.0f, 0.0f }, Turn(core::Vector3::FORWARD, 45.0f)), mesh));
	}


	TEST_CASE("メッシュとメッシュ: 床に箱の形が届けば当たり、1mm離すと当たらない。同じ平面の三角形は、面の中で重なれば当たり、離れると当たらない")
	{
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		const WorldMesh mesh = ToWorld(floor);
		const MeshCollider nearBox = MakeBoxMesh(core::Vector3{ 0.3f, 0.999f, -0.5f });
		const MeshCollider farBox = MakeBoxMesh(core::Vector3{ 0.3f, 1.001f, -0.5f });
		CHECK(OverlapMeshMesh(ToWorld(nearBox), mesh));
		CHECK_FALSE(OverlapMeshMesh(ToWorld(farBox), mesh));

		// 範囲(AABB)は重なるので、分離軸まで調べる配置
		const std::array<std::uint32_t, 3> indices = { 0, 1, 2 };
		const std::array<core::Vector3, 3> triangle = { core::Vector3{ 0.0f, 0.0f, 0.0f }, core::Vector3{ 1.0f, 0.0f, 0.0f }, core::Vector3{ 0.0f, 0.0f, 1.0f } };
		const std::array<core::Vector3, 3> overlapping = { core::Vector3{ 0.499f, 0.0f, 0.499f }, core::Vector3{ 1.5f, 0.0f, 0.5f }, core::Vector3{ 0.5f, 0.0f, 1.5f } };
		const std::array<core::Vector3, 3> separated = { core::Vector3{ 0.501f, 0.0f, 0.501f }, core::Vector3{ 1.5f, 0.0f, 0.5f }, core::Vector3{ 0.5f, 0.0f, 1.5f } };
		const auto makeMesh = [&](const std::array<core::Vector3, 3>& vertices) {
			return MakeMesh(vertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		};
		const MeshCollider triangleMesh = makeMesh(triangle);
		const MeshCollider overlappingMesh = makeMesh(overlapping);
		const MeshCollider separatedMesh = makeMesh(separated);
		CHECK(OverlapMeshMesh(ToWorld(overlappingMesh), ToWorld(triangleMesh)));
		CHECK_FALSE(OverlapMeshMesh(ToWorld(separatedMesh), ToWorld(triangleMesh)));
	}


	TEST_CASE("メッシュとメッシュ: 箱の形どうしは、回さなければ届かず、Z軸で45度回すと角が届く。中に入りきると当たらない")
	{
		const MeshCollider boxMesh = MakeBoxMesh(core::Vector3::ZERO);
		const WorldMesh mesh = ToWorld(boxMesh);
		const MeshCollider straight = MakeBoxMesh(core::Vector3{ 2.4f, 0.0f, 0.0f });
		const MeshCollider turned = MakeBoxMesh(core::Vector3{ 2.4f, 0.0f, 0.0f }, core::Vector3::ONE, Turn(core::Vector3::FORWARD, 45.0f));
		CHECK_FALSE(OverlapMeshMesh(ToWorld(straight), mesh));
		CHECK(OverlapMeshMesh(ToWorld(turned), mesh));

		const MeshCollider large = MakeBoxMesh(core::Vector3::ZERO, core::Vector3{ 2.0f, 2.0f, 2.0f });
		CHECK_FALSE(OverlapMeshMesh(mesh, ToWorld(large)));
	}
} // namespace fangEngine::test
