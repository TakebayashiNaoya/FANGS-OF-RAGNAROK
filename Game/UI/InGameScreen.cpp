/**
 * @file InGameScreen.cpp
 * @brief ゲーム中に出しておく画面の実装
 */
#include "InGameScreen.h"


namespace game
{
	namespace
	{
		constexpr int SORT_ORDER = 0; // いちばん奥
	} // namespace


	InGameScreen::InGameScreen(fangEngine::core::Memory& memory)
		: UIScreen(memory, SORT_ORDER, false)
	{
	}


	void InGameScreen::OnCreate()
	{
		m_healthGauge = &FindUIObject("HealthBar").FindUIParts<fangEngine::ui::UIGauge>();
	}


	void InGameScreen::SetHealth(int hp, int maxHp)
	{
		m_healthGauge->SetRatio(static_cast<float>(hp) / static_cast<float>(maxHp));
	}
} // namespace game
