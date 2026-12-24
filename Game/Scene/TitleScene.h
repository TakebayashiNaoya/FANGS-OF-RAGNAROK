/**
 * @file TitleScene.h
 * @brief タイトルのシーン
 */
#pragma once
#include "Scene/IScene.h"


namespace game
{
	/**
	 * @brief タイトルのシーン。決定で戦闘のレベルを読みに行く
	 */
	class TitleScene : public fangEngine::scene::IScene
	{
	protected:
		void OnUpdate() override;
	};
} // namespace game
