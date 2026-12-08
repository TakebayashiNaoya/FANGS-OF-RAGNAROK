/**
 * @file Collider.h
 * @brief 世界に置いた当たり判定を1つ持つクラス
 */
#pragma once
#include <memory>
#include "Core/Noncopyable.h"
#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	/**
	 * @brief 世界に置いた当たり判定を1つ持つクラス。作れるのはPhysicsWorldだけで、消えると世界から抜ける
	 */
	class Collider : private core::Noncopyable
	{
		friend class PhysicsWorld;


	public:
		~Collider();

		/** @brief レイの結果のbodyと比べたり、レイで飛ばしたりするときに使うID */
		BodyId GetBody() const;

		/**
		 * @brief 位置を設定・取得。
		 * 置き直しても動かない本体のままで、次の問い合わせから新しい位置で当たる
		 */
		void SetPosition(const core::Vector3& position);
		core::Vector3 GetPosition() const;


	private:
		struct Impl;

		Collider(PhysicsWorld::Impl& world, BodyId body);

		std::unique_ptr<Impl> m_impl;
	};
} // namespace fangEngine::physics
