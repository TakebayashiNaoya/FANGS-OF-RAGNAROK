/**
 * @file InGameUI.cpp
 * @brief ゲーム中の画面へ、プレイヤーの値を押し込むゲームオブジェクトの実装
 */
#include "InGameUI.h"

#include "UI/UIContext.h"

#include "Character/Character.h"
#include "InGameScreen.h"


namespace game
{
	InGameUI::InGameUI(fangEngine::ui::UIContext& uiContext, const Character& player)
		: m_uiContext(uiContext)
		, m_player(player)
	{
	}


	void InGameUI::Update()
	{
		const CharacterStatus& status = m_player.Get()->GetStatus();
		m_uiContext.Screens().FindUIScreen<InGameScreen>().SetHealth(status.GetCurrent().hp, status.GetMaster().maxHp);
	}
} // namespace game
