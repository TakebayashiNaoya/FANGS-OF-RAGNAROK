/**
 * @file PhysicsWorldTest.cpp
 * @brief 当たりの窓口のテスト
 * @details LogErrorを通る道はメッセージボックスでビルドが止まるため踏まない。
 */
#include "Physics/PhysicsWorld.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	constexpr std::uint8_t LAYER_STAGE  = 0;
	constexpr std::uint8_t LAYER_PLAYER = 1;
	constexpr std::uint8_t LAYER_ENEMY  = 2;


	TEST_CASE("層の表: 書いた組だけ当たり、引数の順を入れ替えても同じになる")
	{
		PhysicsWorld world;
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);

		CHECK(world.GetLayersCollide(LAYER_STAGE, LAYER_PLAYER));
		CHECK(world.GetLayersCollide(LAYER_PLAYER, LAYER_STAGE));
		CHECK_FALSE(world.GetLayersCollide(LAYER_STAGE, LAYER_ENEMY));
		CHECK_FALSE(world.GetLayersCollide(LAYER_PLAYER, LAYER_PLAYER));
	}


	TEST_CASE("層の表: 当たらないと書き直すと、両側とも当たらなくなる")
	{
		PhysicsWorld world;
		world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);
		world.SetLayersCollide(LAYER_PLAYER, LAYER_STAGE, false);

		CHECK_FALSE(world.GetLayersCollide(LAYER_STAGE, LAYER_PLAYER));
		CHECK_FALSE(world.GetLayersCollide(LAYER_PLAYER, LAYER_STAGE));
	}


	TEST_CASE("作った当たりは有効で、消すと無効になる")
	{
		PhysicsWorld world;
		REQUIRE(world.Initialize());

		const ColliderId sphere  = world.CreateSphere(LAYER_PLAYER, nullptr, core::Vector3::ZERO, 0.5f, 1.0f);
		const ColliderId capsule = world.CreateCapsule(LAYER_PLAYER, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, 0.45f, 1.0f, 1.0f);
		const ColliderId box     = world.CreateBox(LAYER_STAGE, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, core::Vector3::ONE, core::Vector3::ONE);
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
		PhysicsWorld world;
		REQUIRE(world.Initialize());

		CHECK_FALSE(world.IsValid(ColliderId{}));
	}
} // namespace fangEngine::test
