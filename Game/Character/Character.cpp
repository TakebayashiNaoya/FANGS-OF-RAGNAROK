/**
 * @file Character.cpp
 * @brief プレイヤーと敵に共通のキャラクターの実装
 */
#include "Character.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "Animation/AnimationSystem.h"
#include "Core/GameTime.h"
#include "Core/Math/Math.h"
#include "Physics/PhysicsWorld.h"
#include "Render/Scene/RenderScene.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Model/Model.h"
#include "Resource/ResourceManager.h"
#include "CharacterCommand.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float TURN_SPEED        = core::DegreesToRadians(720.0f); // ラジアン毎秒
		constexpr float SPEED_SMOOTH_TIME = 0.2f;                           // 秒
		constexpr float GAIT_FADE_TIME    = 0.25f;                          // 秒
		constexpr float FULL_TURN_RATE    = core::DegreesToRadians(180.0f); // ラジアン毎秒。この角速度で曲がりのクリップだけになる
		constexpr float TURN_SMOOTH_TIME  = 0.15f;                          // 秒

		// スティックの倒し具合の境目。境目の上で行ったり来たりしないよう、下がるときは幅だけ手前で切り替える
		constexpr float TROT_MOVE_AMOUNT = 0.45f;
		constexpr float RUN_MOVE_AMOUNT  = 0.85f;
		constexpr float GAIT_HYSTERESIS  = 0.05f;

		constexpr std::array<const char*, 4> GAIT_STATE_NAMES = { "Idle", "Walk", "Trot", "Run" };
		constexpr std::array<float, 4>        GAIT_SPEEDS      = { 0.0f, 0.94f, 2.4f, 5.6f }; // メートル毎秒。足が滑らないよう、クリップの速さにそろえる


		/** @brief Y軸だけで回した回転から、向きの角度を取り出す */
		float GetYaw(const core::Quaternion& rotation)
		{
			return 2.0f * std::atan2(rotation.y, rotation.w);
		}
	}


	Character::Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& modelFilePath, const std::filesystem::path& animationSetFilePath, std::uint8_t collisionLayer, float capsuleRadius, float capsuleHeight)
		: m_controller(std::move(controller))
		, m_modelFilePath(modelFilePath)
		, m_animationSetFilePath(animationSetFilePath)
		, m_collisionLayer(collisionLayer)
		, m_capsuleRadius(capsuleRadius)
		, m_capsuleHeight(capsuleHeight)
	{
	}


	void Character::Start()
	{
		m_mover = GetPhysicsWorld().CreateCharacterMover(m_collisionLayer, this, m_capsuleRadius, m_capsuleHeight, core::Vector3::ZERO);

		const resource::Model& model = GetResourceManager().Get(m_modelFilePath);
		m_modelRender = GetRenderScene().CreateModelRender(model, m_mover->GetPosition(), m_rotation);

		const resource::AnimationSet& animationSet = GetResourceManager().Get(m_animationSetFilePath);
		m_animator = GetAnimationSystem().CreateAnimator(animationSet, model, *m_modelRender);

		static_assert(GAIT_STATE_NAMES.size() == enGait_Count && GAIT_SPEEDS.size() == enGait_Count, "歩き方の数と表の長さが違います");
		for (size_t gaitIndex = 0; gaitIndex < m_gaitStateIds.size(); ++gaitIndex)
		{
			m_gaitStateIds[gaitIndex] = animationSet.GetStateId(GAIT_STATE_NAMES[gaitIndex]);
		}
		m_animator->Play(m_gaitStateIds[enGait_Idle], 0.0f);
	}


	void Character::Update()
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();

		CharacterCommand command{};
		m_controller->Update(*this, command);

		const bool isMoving = core::LengthSquared(command.moveDirection) > 0.0f;

		// 歩き方を選び、移動どうしの切り替えは足の運びをそろえてつなぐ
		const EnGait gait = SelectGait(isMoving, command.moveAmount);
		if (gait != m_gait) {
			const bool syncPhase = m_gait != enGait_Idle && gait != enGait_Idle;
			m_animator->Play(m_gaitStateIds[gait], GAIT_FADE_TIME, syncPhase);
			m_gait = gait;
		}

		// 速さは歩き方のクリップの速さへ寄せ、足が地面を滑らないようにする
		m_speed = core::SmoothDamp(m_speed, GAIT_SPEEDS[gait], m_speedVelocity, SPEED_SMOOTH_TIME, deltaTime);
		m_mover->Move(command.moveDirection * m_speed, deltaTime);

		// 止まったときに向きが戻らないよう、動いているときだけ進む向きへ回す
		const float previousYaw = GetYaw(m_rotation);
		if (isMoving) {
			const core::Quaternion targetRotation = core::Quaternion::LookRotation(command.moveDirection);
			m_rotation = core::RotateTowards(m_rotation, targetRotation, TURN_SPEED * deltaTime);
		}

		// 1フレームで回った角度から角速度を出し、曲がりのクリップの重みにする
		// 止まっているときは曲がりを戻す
		float targetTurnAmount = 0.0f;
		if (isMoving && deltaTime > 0.0f) {
			const float turnRate = core::WrapAngle(GetYaw(m_rotation) - previousYaw) / deltaTime;
			targetTurnAmount = std::clamp(turnRate / FULL_TURN_RATE, -1.0f, 1.0f);
		}
		m_turnAmount = core::SmoothDamp(m_turnAmount, targetTurnAmount, m_turnAmountVelocity, TURN_SMOOTH_TIME, deltaTime);
		m_animator->SetBlendParameter(m_turnAmount);

		m_modelRender->SetTransform(m_mover->GetPosition(), m_rotation);
	}


	Character::EnGait Character::SelectGait(bool isMoving, float moveAmount) const
	{
		if (isMoving == false) return enGait_Idle;
		const float runThreshold = m_gait == enGait_Run ? RUN_MOVE_AMOUNT - GAIT_HYSTERESIS : RUN_MOVE_AMOUNT;
		if (moveAmount >= runThreshold) return enGait_Run;
		const float trotThreshold = m_gait >= enGait_Trot ? TROT_MOVE_AMOUNT - GAIT_HYSTERESIS : TROT_MOVE_AMOUNT;
		if (moveAmount >= trotThreshold) return enGait_Trot;
		return enGait_Walk;
	}
} // namespace game
