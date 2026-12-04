/**
 * @file PlayerController.h
 * @brief プレイヤーの入力でキャラクターを操作する役
 */
#pragma once
#include "ICharacterController.h"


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
	/**
	 * @brief プレイヤーの入力でキャラクターを操作する役
	 * @details Moveの値を、カメラから見た向きに直してCharacterCommandに書く。
	 */
	class PlayerController : public ICharacterController
	{
	public:
		PlayerController(const fangEngine::input::ActionSet& actions, const fangEngine::render::RenderView& view);

		void Update(const Character& character, CharacterCommand& command) override;


	private:
		const fangEngine::input::ActionSet&   m_actions;
		const fangEngine::render::RenderView& m_view;
	};
} // namespace game
