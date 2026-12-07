/**
 * @file ColliderOwnerTest.cpp
 * @brief 当たりを持つクラスのテスト
 */
#include "Physics/ColliderOwner.h"
#include "Physics/PhysicsWorld.h"
#include "ScopedPhysicsWorld.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;


	TEST_CASE("ColliderOwnerが壊れると、持っていた当たりが消える")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());
		const ColliderId id = world.CreateSphere(0, nullptr, core::Vector3::ZERO, 0.5f, 1.0f);

		{
			ColliderOwner owner;
			owner.Reset(world, id);
			CHECK(world.IsValid(id));
		}

		CHECK_FALSE(world.IsValid(id));
	}


	TEST_CASE("Resetで持ち替えると、前の当たりが消える")
	{
		const ScopedPhysicsWorld scopedWorld;
		PhysicsWorld& world = PhysicsWorld::GetInstance();
		REQUIRE(world.Initialize());
		const ColliderId first = world.CreateSphere(0, nullptr, core::Vector3::ZERO, 0.5f, 1.0f);
		const ColliderId second = world.CreateSphere(0, nullptr, core::Vector3::ZERO, 0.5f, 1.0f);

		ColliderOwner owner;
		owner.Reset(world, first);
		owner.Reset(world, second);

		CHECK_FALSE(world.IsValid(first));
		CHECK(world.IsValid(second));
	}
} // namespace fangEngine::test
