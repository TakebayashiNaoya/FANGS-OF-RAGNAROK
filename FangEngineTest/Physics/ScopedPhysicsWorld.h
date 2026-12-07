/**
 * @file ScopedPhysicsWorld.h
 * @brief テストの中だけPhysicsWorldのシングルトンを作るクラス
 */
#pragma once
#include "Core/Noncopyable.h"
#include "Physics/PhysicsWorld.h"


namespace fangEngine::test
{
	/**
	 * @brief 作るとシングルトンを作り、壊れるときに壊す
	 * @details テストどうしで当たりが混ざらないよう、テストごとに作り直す。
	 */
	class ScopedPhysicsWorld : private core::Noncopyable
	{
	public:
		ScopedPhysicsWorld() { physics::PhysicsWorld::CreateInstance(); }
		~ScopedPhysicsWorld() { physics::PhysicsWorld::DestroyInstance(); }
	};
} // namespace fangEngine::test
