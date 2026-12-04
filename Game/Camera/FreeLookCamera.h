/**
 * @file FreeLookCamera.h
 * @brief 右スティックで回し、キャラクターを追うカメラ
 */
#pragma once
#include "Core/Math/Vector.h"
#include "GameObject/IGameObject.h"


namespace fangEngine::input
{
	class ActionSet;
}
namespace fangEngine::render
{
	class RenderView;
}


namespace game
{
	class Character;


	/**
	 * @brief 右スティックで回し、キャラクターを追うカメラ
	 * @details 結果はRenderViewに書くだけで、移動の向きを決める側はRenderViewを読む。
	 */
	class FreeLookCamera : public fangEngine::gameObject::IGameObject
	{
	public:
		FreeLookCamera(const fangEngine::input::ActionSet& actions, fangEngine::render::RenderView& view, const Character& target);

		fangEngine::gameObject::EnUpdateGroup GetUpdateGroup() const override { return fangEngine::gameObject::enUpdateGroup_Camera; }


	protected:
		void Start() override;
		void Update() override;


	private:
		fangEngine::core::Vector3 GetFocusTarget() const;
		void                      WriteCamera();


	private:
		const fangEngine::input::ActionSet& m_actions;
		fangEngine::render::RenderView&     m_view;
		const Character&                    m_target;

		float                     m_yaw   = 0.0f;
		float                     m_pitch = 0.0f; // 見下ろす向きが正
		fangEngine::core::Vector3 m_focus{};
		fangEngine::core::Vector3 m_focusVelocity{};
	};
} // namespace game
