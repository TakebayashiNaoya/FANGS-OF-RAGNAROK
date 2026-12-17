/**
 * @file InGameScreen.h
 * @brief ゲーム中に出しておく画面
 */
#pragma once
#include "UI/Screen/UIScreen.h"


namespace game
{
	/**
	 * @brief ゲーム中に出しておく画面。HPバーを持つ
	 * 持ち主: UIScreenManager
	 * 持つもの: なし
	 */
	class InGameScreen final : public fangEngine::ui::UIScreen
	{
	public:
		explicit InGameScreen(fangEngine::core::Memory& memory);

		void OnCreate() override;

		/** @brief HPバーを、最大HPに対する今のHPの割合にする */
		void SetHealth(int hp, int maxHp);


	private:
		fangEngine::ui::UIGauge*	m_healthGauge = nullptr;	// 持ち主はUIObject
	};
} // namespace game
