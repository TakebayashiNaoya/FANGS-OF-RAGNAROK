/**
 * @file CharacterMover.cpp
 * @brief キャラクターのカプセルを、当たった面に沿って動かすクラスの実装
 */
#include "CharacterMover.h"
#include <cmath>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	namespace
	{
		constexpr float GRAVITY = 9.8f; // m/s²

		// Conservative Advancementは1e-4m手前で止まる。
		// そこから面に沿って滑ると、次のスイープが接した所から始まり、誤差で近づく向きと判定されて動けなくなる。
		// なので当たったら面から5mm離す。
		constexpr float SKIN_WIDTH = 0.005f;

		// 坂と壁の角を登るとき、坂、壁、2枚の交線に沿った移動で3回使う
		constexpr int MAX_SLIDE_ITERATIONS = 3;

		constexpr float MIN_SLIDE_DISTANCE = 1.0e-4f;

		// 床の段差を降りるとき、これくらいまでは浮かずに下へ吸い付ける
		constexpr float GROUND_PROBE_DISTANCE = 0.05f;

		// 法線のyがこれ以上なら床扱い(傾き50度まで)
		const float MIN_GROUND_NORMAL_Y = std::cos(core::DegreesToRadians(50.0f));
	}


	bool CharacterMover::Initialize(PhysicsWorld& physicsWorld, float radius, float height, std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position)
	{
		m_physicsWorld = &physicsWorld;
		m_halfHeight = height * 0.5f;
		m_position = position;
		m_verticalSpeed = 0.0f;
		m_isOnGround = false;

		const core::Vector3 center = position + core::Vector3::UP * m_halfHeight;
		const ColliderId id = physicsWorld.CreateCapsule(layer, owner, center, core::Quaternion::IDENTITY, radius, height, 1.0f);
		if (physicsWorld.IsValid(id) == false) return false;

		m_collider.Reset(physicsWorld, id);
		return true;
	}


	void CharacterMover::Move(const core::Vector3& desiredVelocity, float deltaTime)
	{
		const core::Vector3 horizontalVelocity{ desiredVelocity.x, 0.0f, desiredVelocity.z };
		Slide(horizontalVelocity * deltaTime);
		MoveVertically(deltaTime);
		SnapToGround();
	}


	void CharacterMover::Slide(const core::Vector3& displacement)
	{
		m_slideCount = 0;

		core::Vector3 remaining = displacement;
		core::Vector3 previousNormal{};
		for (int i = 0; i < MAX_SLIDE_ITERATIONS; ++i) {
			if (core::LengthSquared(remaining) < MIN_SLIDE_DISTANCE * MIN_SLIDE_DISTANCE) return;

			++m_slideCount;
			SweepResult result;
			if (m_physicsWorld->Sweep(m_collider.GetId(), remaining, result) == false) {
				SetPosition(m_position + remaining);
				return;
			}

			const core::Vector3 normal = result.hit.normal;
			MoveToHit(remaining, result.hit.moveRatio, normal);
			remaining = core::ProjectOnPlane(remaining * (1.0f - result.hit.moveRatio), normal);

			// 角では、今の面に沿った残りが前の面へ戻る向きになる。
			// そのまま進むと2枚の面の間を往復するので、2枚の交線に沿う向きだけ残す。
			if (i > 0 && core::Dot(remaining, previousNormal) < 0.0f) {
				const core::Vector3 crease = core::Normalize(core::Cross(previousNormal, normal));
				remaining = crease * core::Dot(remaining, crease);
			}

			// 押した向きに逆らって戻るなら、そこで止める
			if (core::Dot(remaining, displacement) <= 0.0f) return;
			previousNormal = normal;
		}
	}


	void CharacterMover::MoveVertically(float deltaTime)
	{
		if (m_isOnGround) {
			m_verticalSpeed = 0.0f;
			return;
		}

		m_verticalSpeed -= GRAVITY * deltaTime;
		const core::Vector3 displacement = core::Vector3::UP * (m_verticalSpeed * deltaTime);

		SweepResult result;
		if (m_physicsWorld->Sweep(m_collider.GetId(), displacement, result) == false) {
			SetPosition(m_position + displacement);
			return;
		}

		// 床でも天井でも、当たったら縦の速さはなくす
		MoveToHit(displacement, result.hit.moveRatio, result.hit.normal);
		m_verticalSpeed = 0.0f;
	}


	void CharacterMover::SnapToGround()
	{
		m_isOnGround = false;

		// 上へ動いている間に床へ吸い付けると、跳べなくなる
		if (m_verticalSpeed > 0.0f) return;

		const core::Vector3 probe = core::Vector3::UP * -GROUND_PROBE_DISTANCE;
		SweepResult result;
		if (m_physicsWorld->Sweep(m_collider.GetId(), probe, result) == false) return;
		if (result.hit.normal.y < MIN_GROUND_NORMAL_Y) return;

		SetPosition(m_position + probe * result.hit.moveRatio);
		m_isOnGround = true;
		m_verticalSpeed = 0.0f;
	}


	void CharacterMover::MoveToHit(const core::Vector3& displacement, float moveRatio, const core::Vector3& normal)
	{
		SetPosition(m_position + displacement * moveRatio + normal * SKIN_WIDTH);
	}


	void CharacterMover::SetPosition(const core::Vector3& position)
	{
		// 次のスイープが今の位置から始まるよう、動くたびに世界の当たりも書き換える
		m_position = position;
		m_physicsWorld->SetTransform(m_collider.GetId(), position + core::Vector3::UP * m_halfHeight, core::Quaternion::IDENTITY);
	}
} // namespace fangEngine::physics
