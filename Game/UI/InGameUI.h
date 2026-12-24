/**
 * @file InGameUI.h
 * @brief ゲーム中の画面へ、プレイヤーの値を押し込むゲームオブジェクト
 */
#pragma once
#include "GameObject/IGameObject.h"
#include "GameObject/ObjectRef.h"


namespace fangEngine::ui
{
	class UIContext;
}


namespace game
{
	class Character;


	/**
	 * @brief ゲーム中の画面へ、プレイヤーの値を押し込む
	 * 持ち主: GameObjectManager
	 * 持つもの: なし
	 */
	class InGameUI : public fangEngine::gameObject::IGameObject
	{
	public:
		InGameUI(fangEngine::ui::UIContext& uiContext, const Character& player);

		// このフレームに減ったHPまで映すため、ゲームの更新の後に読む
		fangEngine::gameObject::EnUpdateGroup GetUpdateGroup() const override { return fangEngine::gameObject::enUpdateGroup_Late; }


	protected:
		void Update() override;


	private:
		fangEngine::ui::UIContext&	m_uiContext;
		fangEngine::gameObject::ObjectRef<const Character>	m_player;
	};
} // namespace game
