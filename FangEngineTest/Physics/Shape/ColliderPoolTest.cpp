/**
 * @file ColliderPoolTest.cpp
 * @brief 形ごとの当たりの入れ物のテスト
 */
#include <vector>
#include "Physics/Shape/ColliderPool.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;


	TEST_CASE("消した枠を作り直すと、同じ番号の枠を使う")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 1);

		const ColliderId oldId = pool.Create()->id;
		pool.Destroy(oldId);
		SphereCollider* recreated = pool.Create();

		REQUIRE(recreated != nullptr);
		CHECK(recreated->id.index == oldId.index);
		CHECK(pool.Find(recreated->id) == recreated);
	}


	TEST_CASE("消した直後のIDは無効になる")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 1);

		const ColliderId id = pool.Create()->id;
		pool.Destroy(id);

		CHECK(pool.Find(id) == nullptr);
	}


	TEST_CASE("2回消しても、空きは1つしか増えない")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 2);
		const ColliderId id = pool.Create()->id;
		REQUIRE(pool.GetFreeCount() == 1);

		pool.Destroy(id);
		pool.Destroy(id);

		CHECK(pool.GetFreeCount() == 2);
	}


	TEST_CASE("ForEachは消した枠を回らない")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 3);
		const ColliderId first = pool.Create()->id;
		const ColliderId second = pool.Create()->id;
		const ColliderId third = pool.Create()->id;
		pool.Destroy(second);

		std::vector<std::uint32_t> visited;
		pool.ForEach([&visited](const SphereCollider& sphere) { visited.push_back(sphere.id.index); });

		REQUIRE(visited.size() == 2);
		CHECK(visited[0] == first.index);
		CHECK(visited[1] == third.index);
	}


	TEST_CASE("満杯ならnullptrを返す")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 1);
		pool.Create();

		CHECK(pool.Create() == nullptr);
	}


	TEST_CASE("形の種類が違うIDは見つからない")
	{
		ColliderPool<SphereCollider> pool;
		pool.Initialize(enShapeType_Sphere, 1);
		ColliderId id = pool.Create()->id;
		id.shapeType = enShapeType_Box;

		CHECK(pool.Find(id) == nullptr);
	}
} // namespace fangEngine::test
