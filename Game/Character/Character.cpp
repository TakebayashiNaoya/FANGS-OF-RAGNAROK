/**
 * @file Character.cpp
 * @brief プレイヤーと敵に共通のキャラクターの実装
 */
#include "Character.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "Core/GameTime.h"
#include "Core/Math/Math.h"

#include "Resource/ResourceManager.h"
#include "Resource/Model/Model.h"
#include "Resource/Animation/AnimationResource.h"

#include "Render/Scene/ModelInitData.h"
#include "Render/Scene/RenderScene.h"

#include "Animation/AnimationSystem.h"
#include "Animation/RootMotion.h"

#include "Physics/PhysicsWorld.h"

#include "Audio/AudioSystem.h"

#include "CharacterCommand.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float TURN_SPEED        = core::DegreesToRadians(360.0f); // ラジアン毎秒
		constexpr float SPEED_SMOOTH_TIME = 0.2f;                           // 秒
		constexpr float FULL_TURN_RATE    = core::DegreesToRadians(180.0f); // ラジアン毎秒。この角速度で曲がりのクリップだけになる
		constexpr float TURN_SMOOTH_TIME  = 0.15f;                          // 秒

		// 攻撃の当たり
		constexpr float       ATTACK_SPHERE_RADIUS = 0.4f;  // m。仮の値
		constexpr const char* HIT_EVENT_NAME       = "Hit";
		constexpr int         MAX_OVERLAP_COUNT    = 8;     // 1フレームで調べる重なりの数


		/** @brief Y軸だけで回した回転から、向きの角度を取り出す */
		float GetYaw(const core::Quaternion& rotation)
		{
			return 2.0f * std::atan2(rotation.y, rotation.w);
		}
	}


	Character::Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& parameterFilePath, std::uint8_t collisionLayer, std::uint8_t attackCollisionLayer, const char* attackBoneName, float capsuleRadius, float capsuleHeight, const core::Vector3& startPosition, const core::Quaternion& startRotation, const Character* target)
		: m_controller(std::move(controller))
		, m_parameterFilePath(parameterFilePath)
		, m_collisionLayer(collisionLayer)
		, m_attackCollisionLayer(attackCollisionLayer)
		, m_attackBoneName(attackBoneName)
		, m_capsuleRadius(capsuleRadius)
		, m_capsuleHeight(capsuleHeight)
		, m_startPosition(startPosition)
		, m_rotation(startRotation)
	{
		if (target != nullptr) {
			m_target = *target;
		}
	}


	void Character::Start()
	{
		m_status.Setup(GetResourceManager().FindResourceBank<CharacterParameterBank>().Find(m_parameterFilePath));

		m_mover = GetPhysicsWorld().CreateCharacterMover(m_collisionLayer, this, m_capsuleRadius, m_capsuleHeight, m_startPosition);
		m_attackCollider = GetPhysicsWorld().CreateStaticSensorSphere(m_attackCollisionLayer, m_startPosition, ATTACK_SPHERE_RADIUS);

		const resource::Model& model = GetResourceManager().GetModel(m_status.GetMaster().modelFilePath);
		render::ModelInitData modelInitData{};
		modelInitData.model = &model;
		m_modelRender = GetRenderScene().CreateModelRender(modelInitData);
		m_modelRender->SetTransform(m_mover->GetPosition(), m_rotation);

		const resource::AnimationSet& animationSet = GetResourceManager().GetAnimationSet(m_status.GetMaster().animationSetFilePath);
		m_animator = GetAnimationSystem().CreateAnimator(animationSet, model, *m_modelRender);
		m_attackBone = m_animator->FindBone(m_attackBoneName);

		m_stateMachine = CreateStateMachine();
	}


	void Character::Update()
	{
		// 攻撃の球をいつも骨に付けておく。骨はEvaluateの前のため、前のフレームの姿勢になる
		m_attackCollider->SetPosition(core::TransformPoint(m_animator->GetBoneWorld(m_attackBone), core::Vector3::ZERO));

		CharacterCommand command{};
		m_controller->Update(*this, command);

		m_stateMachine->SetCommand(command);
		m_stateMachine->Update();

		m_modelRender->SetTransform(m_mover->GetPosition(), m_rotation);
	}


	void Character::Damage(int damage)
	{
		m_status.Damage(damage);
	}


	void Character::PlayAnimation(std::string_view animationStateName, float fadeSeconds, bool syncPhase)
	{
		// ステートが替わるときだけ呼ぶため、名前から番号を毎回引く
		m_animator->Play(m_animator->GetAnimationSet().GetStateId(animationStateName), fadeSeconds, syncPhase);
	}


	bool Character::IsPlayingAnimation() const
	{
		return m_animator->IsFinished() == false;
	}


	bool Character::IsIntervalEventActive(std::string_view name) const
	{
		return m_animator->IsIntervalEventActive(name);
	}


	void Character::CheckAttackHit()
	{
		// 相打ちが起きないように、死んでたら攻撃させない
		if (IsDead() || m_hasAttackHit || m_animator->IsIntervalEventActive(HIT_EVENT_NAME) == false) return;

		// 壁(オーナーなし)と死体には当てない
		std::array<physics::HitResult, MAX_OVERLAP_COUNT> results{};
		const int count = m_attackCollider->Overlap(results);
		for (int i = 0; i < count; ++i)
		{
			Character* target = dynamic_cast<Character*>(results[i].owner);
			if (target == nullptr || target->IsDead()) continue;
			m_hasAttackHit = true;
			target->Damage(m_status.GetCurrent().attackPower);
			audio::AudioSystem::GetInstance().Play(m_status.GetMaster().hitSoundFilePath);
			return;
		}
	}


	void Character::MoveByCommand(const CharacterCommand& command, float speed)
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();
		const bool  isMoving  = command.IsMoving();

		// 速さは歩き方のクリップの速さへ寄せ、足が地面を滑らないようにする。クリップを速く流すぶん、進む速さにも同じ倍率を掛ける
		m_speed = core::SmoothDamp(m_speed, speed * m_animator->GetSpeed(), m_speedVelocity, SPEED_SMOOTH_TIME, deltaTime);

		// 止まったときに向きが戻らないよう、動いているときだけスティックの向きへ回す
		const float previousYaw = GetYaw(m_rotation);
		if (isMoving) {
			const core::Quaternion targetRotation = core::Quaternion::LookRotation(command.moveDirection);
			m_rotation = core::RotateTowards(m_rotation, targetRotation, TURN_SPEED * deltaTime);
		}

		// スティックの向きではなく今の前へ進み、体が回るのに合わせて弧を描いて曲がる
		// スティックを離したあとも止まるまでは前へ進め、速さが落ちるぶんだけ滑らかに止める
		m_mover->Move(core::Rotate(m_rotation, core::Vector3::FORWARD) * m_speed, deltaTime);

		// 1フレームで回った角度から角速度を出し、曲がりのクリップの重みにする
		// 止まっているときは曲がりを戻す
		float targetTurnAmount = 0.0f;
		if (isMoving && deltaTime > 0.0f) {
			const float turnRate = core::WrapAngle(GetYaw(m_rotation) - previousYaw) / deltaTime;
			targetTurnAmount = std::clamp(turnRate / FULL_TURN_RATE, -1.0f, 1.0f);
		}
		m_turnAmount = core::SmoothDamp(m_turnAmount, targetTurnAmount, m_turnAmountVelocity, TURN_SMOOTH_TIME, deltaTime);
		m_animator->SetBlendParameter(m_turnAmount);
	}


	void Character::SetBlendParameter(float value)
	{
		m_animator->SetBlendParameter(value);
	}


	void Character::TurnTowards(const core::Quaternion& rotation, float turnSpeed)
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();
		m_rotation = core::RotateTowards(m_rotation, rotation, turnSpeed * deltaTime);
	}


	void Character::MoveByRootMotion(const core::Quaternion& travelRotation)
	{
		const float                  deltaTime  = core::GameTime::GetInstance().GetDeltaTime();
		const animation::RootMotion& rootMotion = m_animator->GetRootMotion();

		// クリップの動きは体の向きではなくtravelRotationから見て出す。回避で体が回っている途中も、跳ぶ向きへ進むため
		const core::Vector3 velocity = animation::CalculateRootMotionVelocity(rootMotion, travelRotation, deltaTime);
		m_mover->Move(velocity, deltaTime);
		m_rotation = core::Quaternion::AngleAxis(core::Vector3::UP, rootMotion.deltaYaw) * m_rotation;

		// 歩き方へ戻ったとき、攻撃の前の速さから落ちていかないよう、今の前への速さに置き換えておく
		// かみつきは最後に後ろへ戻るため、長さで置くと待機へ戻った瞬間に前へ進んでしまう。後ろ向きは0にする
		const float forwardSpeed = core::Dot(velocity, core::Rotate(m_rotation, core::Vector3::FORWARD));
		m_speed         = std::max(forwardSpeed, 0.0f);
		m_speedVelocity = 0.0f;
	}
} // namespace game
