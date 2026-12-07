/**
 * @file WorldShapeTest.cpp
 * @brief 世界の座標の形に直す処理のテスト
 */
#include <array>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Shape/Collider.h"
#include "Physics/Shape/WorldShape.h"
#include "Physics/TestMesh.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;


	TEST_CASE("球: 位置と倍率が掛かり、負の倍率でも半径は正になる")
	{
		SphereCollider collider;
		collider.position = core::Vector3{ 1.0f, 2.0f, 3.0f };
		collider.radius = 0.5f;
		collider.scale = 2.0f;

		const WorldSphere sphere = ToWorld(collider);
		CHECK(IsNear(sphere.center, core::Vector3{ 1.0f, 2.0f, 3.0f }));
		CHECK(sphere.radius == doctest::Approx(1.0f));

		collider.scale = -2.0f;
		CHECK(ToWorld(collider).radius == doctest::Approx(1.0f));
	}


	TEST_CASE("カプセル: Z軸で90度回すと、芯の線分がX軸に沿い、倍率で長さと半径が伸びる")
	{
		CapsuleCollider collider;
		collider.position = core::Vector3{ 1.0f, 0.0f, 0.0f };
		collider.rotation = core::Quaternion::AngleAxis(core::Vector3{ 0.0f, 0.0f, 1.0f }, core::DegreesToRadians(90.0f));
		collider.radius = 0.5f;
		collider.halfSegmentLength = 0.5f;
		collider.scale = 2.0f;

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
		collider.scale = core::Vector3{ 2.0f, 1.0f, 0.5f };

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

		const Bounds bounds = ComputeBounds(ToWorld(collider));
		const float diagonal = std::sqrt(2.0f);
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


	TEST_CASE("平らな辺: 床の2枚は対角線だけ、箱の形は面の対角線だけに印が付く。外周と箱の縁には付かない")
	{
		// 床の三角形(0, 1, 2)の辺CAと、(0, 2, 3)の辺ABが、対角線0-2
		const MeshCollider floor = MakeFloorMesh(core::Vector3::ZERO, 1.0f);
		REQUIRE(floor.flatEdgeMasks.size() == 2);
		CHECK(floor.flatEdgeMasks[0] == FLAT_EDGE_CA);
		CHECK(floor.flatEdgeMasks[1] == FLAT_EDGE_AB);

		// -Xの面の三角形(0, 4, 6)は、辺CAの6-0が面の対角線
		const MeshCollider box = MakeBoxMesh(core::Vector3::ZERO);
		REQUIRE(box.flatEdgeMasks.size() == 12);
		CHECK(box.flatEdgeMasks[0] == FLAT_EDGE_CA);
	}


	TEST_CASE("平らな辺: 裏返しにつながる2枚も平らとし、5度より大きく折れると平らでない")
	{
		const std::array<core::Vector3, 4> vertices = {
			core::Vector3{ 0.0f, 0.0f, 0.0f },
			core::Vector3{ 1.0f, 0.0f, 0.0f },
			core::Vector3{ 0.0f, 0.0f, 1.0f },
			core::Vector3{ 1.0f, 0.0f, 1.0f },
		};
		// 2枚目は巻く向きが逆
		const std::array<std::uint32_t, 6> indices = { 0, 1, 2, 1, 2, 3 };
		const MeshCollider flipped = MakeMesh(vertices, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		CHECK(flipped.flatEdgeMasks[0] == FLAT_EDGE_BC);
		CHECK(flipped.flatEdgeMasks[1] == FLAT_EDGE_AB);

		// 4つ目の頂点を持ち上げて、6度ほど折る
		std::array<core::Vector3, 4> bent = vertices;
		bent[3].y = 0.15f;
		const MeshCollider folded = MakeMesh(bent, indices, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE);
		CHECK(folded.flatEdgeMasks[0] == 0);
		CHECK(folded.flatEdgeMasks[1] == 0);
	}
} // namespace fangEngine::test
