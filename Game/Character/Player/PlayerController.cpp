/**
 * @file PlayerController.cpp
 * @brief プレイヤーの入力でキャラクターを操作する役の実装
 */
#include "PlayerController.h"

#include "Core/Math/Math.h"

#include "Input/Action/ActionSet.h"

#include "Render/Scene/RenderView.h"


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
		const core::Vector2 input = m_actions.Get(input::Action::Move).GetVector2();

		// Moveの上をカメラの前、右をカメラの右にする
		// カメラが見下ろしていても地面に沿って歩くよう、視線を水平に落とす。
		const render::CameraData& camera  = m_view.GetCamera();
		const core::Vector3       forward = core::Normalize(core::ProjectOnPlane(camera.target - camera.position, core::Vector3::UP));
		const core::Vector3       right   = core::Cross(core::Vector3::UP, forward);
		const core::Vector3       move    = right * input.x + forward * input.y;

		command.moveDirection = core::Normalize(move);
		command.moveAmount    = core::Saturate(core::Length(move));

		// 押した瞬間だけ見る。押し続けても攻撃や回避を繰り返さないため
		command.isAttackRequested = m_actions.Get(input::Action::Attack).IsPressed();

		// スティックを倒した向きへ跳ぶ。倒していなければ跳ばない
		if (m_actions.Get(input::Action::Dodge).IsPressed() && command.IsMoving()) {
			command.dodgeDirection = command.moveDirection;
		}
	}
} // namespace game
