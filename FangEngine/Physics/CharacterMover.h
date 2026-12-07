/**
 * @file CharacterMover.h
 * @brief キャラクターのカプセルを、当たった面に沿って動かすクラス
 */
#pragma once
#include <cstdint>
#include "Core/Math/Vector.h"
#include "Core/Noncopyable.h"
#include "Physics/ColliderOwner.h"


namespace fangEngine::physics
{
	class PhysicsWorld;


	/**
	 * @brief キャラクターのカプセルを、当たった面に沿って動かすクラス
	 * @details 水平の移動と縦の移動を分けて動かす。
	 * 一緒に動かすと、重力のぶんが面に沿う移動に変わり、坂で勝手に滑るため。
	 * 位置はMoveを呼んだその場で決まる。
	 */
	class CharacterMover : private core::Noncopyable
	{
	public:
		/**
		 * @brief 自分のカプセルを世界に登録する
		 * @details ほかのキャラクターから当たれるよう、カプセルは世界に置いたまま持つ。
		 * @param height 半球を含めた全高
		 * @param position 足元
		 */
		bool Initialize(PhysicsWorld& physicsWorld, float radius, float height, std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position);

		/**
		 * @param desiredVelocity 水平の速度(m/s)。yは使わず、縦は重力から中で決める
		 */
		void Move(const core::Vector3& desiredVelocity, float deltaTime);

		const core::Vector3& GetPosition() const { return m_position; } // 足元
		bool IsOnGround() const { return m_isOnGround; }

		// 直前のMoveで、水平の移動をスイープした回数
		int GetSlideCount() const { return m_slideCount; }


	private:
		void Slide(const core::Vector3& displacement);
		void MoveVertically(float deltaTime);
		void SnapToGround();

		// 当たった位置まで進め、法線の向きへSKIN_WIDTHだけ離す
		void MoveToHit(const core::Vector3& displacement, float moveRatio, const core::Vector3& normal);
		void SetPosition(const core::Vector3& position);


	private:
		PhysicsWorld* m_physicsWorld = nullptr;
		ColliderOwner m_collider;
		float         m_halfHeight = 0.0f; // 足元からカプセルの中心まで

		core::Vector3 m_position{};
		float         m_verticalSpeed = 0.0f; // 上が正(m/s)
		bool          m_isOnGround    = false;
		int           m_slideCount    = 0;
	};
} // namespace fangEngine::physics
