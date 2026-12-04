/**
 * @file FreeLookCamera.cpp
 * @brief 右スティックで回し、キャラクターを追うカメラの実装
 */
#include "FreeLookCamera.h"
#include "Character/Character.h"
#include "Core/GameTime.h"
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Input/ActionSet.h"
#include "Render/RenderView.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float DISTANCE           = 3.5f;                           // メートル
		constexpr float FOCUS_HEIGHT       = 1.0f;                           // 足元から注視点までのメートル
		constexpr float LOOK_SPEED         = core::DegreesToRadians(150.0f); // ラジアン毎秒
		constexpr float FOLLOW_SMOOTH_TIME = 0.1f;                           // 秒
		constexpr float INITIAL_PITCH      = core::DegreesToRadians(20.0f);
		constexpr float MIN_PITCH          = core::DegreesToRadians(-15.0f);
		constexpr float MAX_PITCH          = core::DegreesToRadians(60.0f);
	}


	FreeLookCamera::FreeLookCamera(const input::ActionSet& actions, render::RenderView& view, const Character& target)
		: m_actions(actions)
		, m_view(view)
		, m_target(target)
		, m_pitch(INITIAL_PITCH)
	{
	}


	void FreeLookCamera::Start()
	{
		// 1フレーム目のGameplayが読むため、追従を待たずに書いておく
		m_focus = GetFocusTarget();
		WriteCamera();
	}


	void FreeLookCamera::Update()
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();

		// スティックの右で視線を右へ、上で視線を上へ回す
		const core::Vector2 look = m_actions.Get(input::Action::Look).GetVector2();
		m_yaw   = core::WrapAngle(m_yaw + look.x * LOOK_SPEED * deltaTime);
		m_pitch = core::Clamp(m_pitch - look.y * LOOK_SPEED * deltaTime, MIN_PITCH, MAX_PITCH);

		m_focus = core::SmoothDamp(m_focus, GetFocusTarget(), m_focusVelocity, FOLLOW_SMOOTH_TIME, deltaTime);
		WriteCamera();
	}


	core::Vector3 FreeLookCamera::GetFocusTarget() const
	{
		return m_target.GetPosition() + core::Vector3::UP * FOCUS_HEIGHT;
	}


	void FreeLookCamera::WriteCamera()
	{
		const core::Vector3 forward = core::Rotate(core::Quaternion::FromEuler(m_pitch, m_yaw, 0.0f), core::Vector3::FORWARD);

		render::CameraData camera = m_view.GetCamera();
		camera.target   = m_focus;
		camera.position = m_focus - forward * DISTANCE;
		m_view.SetCamera(camera);
	}
} // namespace game
