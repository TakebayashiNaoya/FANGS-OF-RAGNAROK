/**
 * @file PhysicsWorldTest.cpp
 * @brief 固定ステップの回数と、層の表のテスト
 */
#include "Physics/PhysicsWorld.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;


	TEST_CASE("StepFixedは溜まった時間から1/60秒ずつ、上限2回まで進める")
	{
		PhysicsWorld world;

		CHECK(world.StepFixed(0.0f) == 0);
		CHECK(world.StepFixed(1.0f / 120.0f) == 0);
		// 前の1/120秒の余りを持ち越して1回になる
		CHECK(world.StepFixed(1.0f / 120.0f) == 1);
		CHECK(world.StepFixed(1.0f / 60.0f) == 1);
		CHECK(world.StepFixed(1.0f / 30.0f) == 2);
		CHECK(world.StepFixed(0.1f) == 2);
		// 上限で捨てたぶんは持ち越さない
		CHECK(world.StepFixed(0.0f) == 0);
	}


	TEST_CASE("層の表は書いた組だけ当たり、引数の順に関係なく、falseで戻せる")
	{
		PhysicsWorld world;
		world.SetLayersCollide(0, 1, true);

		CHECK(world.GetLayersCollide(0, 1));
		CHECK(world.GetLayersCollide(1, 0));
		CHECK(world.GetLayersCollide(0, 0) == false);
		CHECK(world.GetLayersCollide(1, 2) == false);

		world.SetLayersCollide(1, 0, false);
		CHECK(world.GetLayersCollide(0, 1) == false);
	}


	TEST_CASE("層の番号が32以上なら断る")
	{
		PhysicsWorld world;
		world.SetLayersCollide(32, 0, true);

		CHECK(world.GetLayersCollide(32, 0) == false);
		CHECK(world.GetLayersCollide(31, 31) == false);
	}


	TEST_CASE("世界を2つ作り、片方を壊しても、残りの世界は進められる")
	{
		PhysicsWorld remainingWorld;
		{
			PhysicsWorld destroyedWorld;
			destroyedWorld.SetLayersCollide(0, 1, true);
		}

		remainingWorld.SetLayersCollide(0, 1, true);
		CHECK(remainingWorld.GetLayersCollide(0, 1));
		CHECK(remainingWorld.StepFixed(1.0f / 60.0f) == 1);
	}
} // namespace fangEngine::test
