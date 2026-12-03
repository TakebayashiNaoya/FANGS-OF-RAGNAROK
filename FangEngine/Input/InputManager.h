/**
 * @file InputManager.h
 * @brief パッドを読み、アクションに直すクラス
 */
#pragma once
#include "Core/Noncopyable.h"
#include "Input/SdlGamepadReader.h"
#include "Input/ActionSet.h"


namespace fangEngine::input
{
	/**
	 * @brief パッドを読み、アクションに直すクラス
	 * @details SDLの初期化と開いたパッドを持ち、壊す順があるため、シングルトンにせずApplicationが持つ。
	 * ゲームオブジェクトにはGetActionsの参照を渡す。
	 */
	class InputManager : private core::Noncopyable
	{
	public:
		/**
		 * @brief パッドの読み手を初期化する
		 * @return 初期化できたらtrue、失敗したらfalse
		 */
		bool Initialize();

		/**
		 * @brief パッドを読み、アクションを今のフレームの値に入れ替える
		 * @details フレームの中で値が変わらないよう、ゲームオブジェクトの更新より前に1回だけ呼ぶ。
		 */
		void Update();

		const ActionSet& GetActions() const { return m_actions; }


	private:
		SdlGamepadReader m_gamepadReader;
		ActionSet        m_actions;
	};
} // namespace fangEngine::input
