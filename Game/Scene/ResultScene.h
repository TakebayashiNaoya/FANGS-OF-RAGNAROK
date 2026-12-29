/**
 * @file ResultScene.h
 * @brief 戦闘の結果のシーン
 */
#pragma once
#include "Scene/IScene.h"

#include "Battle/BattleResult.h"


namespace game
{
	/**
	 * @brief 戦闘の結果のシーン。決定でタイトルへ戻る
	 */
	class ResultScene : public fangEngine::scene::IScene
	{
	public:
		explicit ResultScene(BattleResult result) : m_result(result) {}


	protected:
		void OnEnter() override;
		void OnUpdate() override;


	private:
		BattleResult m_result;
	};
} // namespace game
