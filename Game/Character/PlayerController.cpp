/**
 * @file PlayerController.cpp
 * @brief パッドの入力でキャラクターを操作する役の実装
 */
#include "PlayerController.h"
#include "Core/Math/Math.h"
#include "Input/ActionSet.h"
#include "Render/RenderView.h"


namespace game
{
	using namespace fangEngine;


	PlayerController::PlayerController(const input::ActionSet& actions, const render::RenderView& view)
		: m_actions(actions)
		, m_view(view)
	{
	}


	void PlayerController::Update(const Character&, CharacterCommand& command)
	{
		const core::Vector2 stick = m_actions.Get(input::Action::Move).GetVector2();

		// スティックの上をカメラの前、右をカメラの右にする
		// カメラが見下ろしていても地面に沿って歩くよう、視線を水平に落とす。
		const render::CameraData& camera  = m_view.GetCamera();
		const core::Vector3       forward = core::Normalize(core::ProjectOnPlane(camera.target - camera.position, core::Vector3::UP));
		const core::Vector3       right   = core::Cross(core::Vector3::UP, forward);
		const core::Vector3       move    = right * stick.x + forward * stick.y;

		command.moveDirection = core::Normalize(move);
		command.moveAmount    = core::Saturate(core::Length(move));
	}
} // namespace game
