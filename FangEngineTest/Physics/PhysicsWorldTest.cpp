/**
 * @file PhysicsWorldTest.cpp
 * @brief 当たりの窓口のテスト
 * @details LogErrorを通る道はメッセージボックスでビルドが止まるため踏まない。
 */
#include "Physics/PhysicsWorld.h"
#include "ScopedPhysicsWorld.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	constexpr std::uint8_t LAYER_STAGE  = 0;
	constexpr std::uint8_t LAYER_PLAYER = 1;
	constexpr std::uint8_t LAYER_ENEMY  = 2;


	TEST_CASE("層の表: 書いた組だけ当たり、引数の順を入れ替えても同じになる")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);

		CHECK(world.GetLayersCollide(LAYER_STAGE, LAYER_PLAYER));
		CHECK(world.GetLayersCollide(LAYER_PLAYER, LAYER_STAGE));
		CHECK_FALSE(world.GetLayersCollide(LAYER_STAGE, LAYER_ENEMY));
		CHECK_FALSE(world.GetLayersCollide(LAYER_PLAYER, LAYER_PLAYER));
	}


	TEST_CASE("層の表: 当たらないと書き直すと、両側とも当たらなくなる")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);
		world.SetLayersCollide(LAYER_PLAYER, LAYER_STAGE, false);

		CHECK_FALSE(world.GetLayersCollide(LAYER_STAGE, LAYER_PLAYER));
		CHECK_FALSE(world.GetLayersCollide(LAYER_PLAYER, LAYER_STAGE));
	}


	TEST_CASE("作った当たりは有効で、消すと無効になる")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());

		const ColliderId sphere = world.CreateSphere(LAYER_PLAYER, nullptr, core::Vector3::ZERO, 0.5f, 1.0f);
		const ColliderId capsule = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, 0.45f, 1.0f, 1.0f);
		const ColliderId box = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE, core::Vector3::ONE);
		CHECK(world.IsValid(sphere));
		CHECK(world.IsValid(capsule));
		CHECK(world.IsValid(box));

		world.Destroy(sphere);
		world.Destroy(capsule);
		world.Destroy(box);
		CHECK_FALSE(world.IsValid(sphere));
		CHECK_FALSE(world.IsValid(capsule));
		CHECK_FALSE(world.IsValid(box));
	}


	TEST_CASE("初めの値のIDは無効になる")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());

		CHECK_FALSE(world.IsValid(ColliderId{}));
	}

	TEST_CASE("ForEachOverlap: 重なる相手だけを返し、自分、無効な相手、層の表で当たらない相手は飛ばす")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);

		// 半径0.5mのカプセルの横に並べる。遠い箱のほかはどれも形として重なる
		const ColliderId player = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, 0.5f, 2.0f, 1.0f);
		const ColliderId wall = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 1.4f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, core::Vector3{ 2.0f, 2.0f, 2.0f }, core::Vector3::ONE);
		const ColliderId disabled = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ -1.4f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, core::Vector3{ 2.0f, 2.0f, 2.0f }, core::Vector3::ONE);
		const ColliderId farWall = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 10.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, core::Vector3{ 2.0f, 2.0f, 2.0f }, core::Vector3::ONE);
		const ColliderId otherPlayer = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3{ 0.0f, 0.0f, 0.9f }, core::Quaternion::IDENTITY, 0.5f, 2.0f, 1.0f);
		world.SetEnabled(disabled, false);
		REQUIRE(world.IsValid(farWall));
		REQUIRE(world.IsValid(otherPlayer));

		int count = 0;
		ColliderId found{};
		world.ForEachOverlap(player, [&](const ColliderBase& other) {
			++count;
			found = other.id;
		});
		CHECK(count == 1);
		CHECK(found.shapeType == wall.shapeType);
		CHECK(found.index == wall.index);
	}


	TEST_CASE("Sweep: いちばん早く当たる相手を返し、自分、無効な相手、層の表で当たらない相手は飛ばす")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);

		// 半径0.5mのカプセルを+Xへ10m動かす。道筋の手前から、無効な箱、敵の層の箱、壁、遠い壁が並ぶ
		const core::Vector3 boxSize{ 2.0f, 2.0f, 2.0f };
		const ColliderId player = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, 0.5f, 2.0f, 1.0f);
		const ColliderId disabled = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 3.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, boxSize, core::Vector3::ONE);
		const ColliderId enemy = world.CreateBox(LAYER_ENEMY, nullptr, core::Vector3{ 4.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, boxSize, core::Vector3::ONE);
		const ColliderId wall = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 6.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, boxSize, core::Vector3::ONE);
		const ColliderId farWall = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 8.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, boxSize, core::Vector3::ONE);
		world.SetEnabled(disabled, false);
		REQUIRE(world.IsValid(enemy));
		REQUIRE(world.IsValid(farWall));

		// 壁の面x = 5に、カプセルの側面が届くまで4.5m
		SweepResult result;
		REQUIRE(world.Sweep(player, core::Vector3{ 10.0f, 0.0f, 0.0f }, result));
		CHECK(result.collider.shapeType == wall.shapeType);
		CHECK(result.collider.index == wall.index);
		CHECK(result.hit.moveRatio == doctest::Approx(0.45f).epsilon(1.0e-4f));
	}


	TEST_CASE("Sweep: 始点と終点では離れていて、途中だけ通る薄い箱にも当たる")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);

		const ColliderId player = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, 0.5f, 2.0f, 1.0f);
		world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 5.0f, 0.0f, 0.0f }, core::Quaternion::IDENTITY, core::Vector3{ 0.1f, 2.0f, 2.0f }, core::Vector3::ONE);

		// 板の面x = 4.95に、カプセルの側面が届くまで4.45m
		SweepResult result;
		REQUIRE(world.Sweep(player, core::Vector3{ 10.0f, 0.0f, 0.0f }, result));
		CHECK(result.hit.moveRatio == doctest::Approx(0.445f).epsilon(1.0e-4f));
	}


	TEST_CASE("Sweep: 無効なIDを動かしても当たらない")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());

		SweepResult result;
		CHECK_FALSE(world.Sweep(ColliderId{}, core::Vector3{ 1.0f, 0.0f, 0.0f }, result));
	}
} // namespace fangEngine::test
