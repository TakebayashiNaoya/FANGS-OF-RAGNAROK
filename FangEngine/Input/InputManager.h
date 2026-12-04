/**
 * @file InputManager.h
 * @brief パッドとキーボードを読み、アクションに直すクラス
 */
#pragma once
#include "Core/Noncopyable.h"
#include <Windows.h>
#include "Input/SdlGamepadReader.h"
#include "Input/Win32KeyboardMouseReader.h"
#include "Input/ActionSet.h"


namespace fangEngine::input
{
	/**
	 * @brief パッドとキーボードを読み、アクションに直すクラス
	 * @details SDLの初期化と開いたパッドを持ち、壊す順があるため、シングルトンにせずApplicationが持つ。
	 * ゲームオブジェクトにはGetActionsの参照を渡す。
	 */
	class InputManager : private core::Noncopyable
	{
	public:
		/**
		 * @brief パッドとキーボードの読み手を初期化する
		 * @param window キーボードとマウスの入力を受けるウィンドウ
		 * @return 初期化できたらtrue、失敗したらfalse
		 */
		bool Initialize(HWND window);

		/**
		 * @brief ウィンドウのメッセージから、マウスの移動を受け取る
		 * @param message PeekMessageWで取り出したメッセージ
		 */
		void HandleMessage(const MSG& message) { m_keyboardMouseReader.HandleMessage(message); }

		/**
		 * @brief カーソルを隠して中央に固定するかを決める
		 * @param enabled 固定するならtrue
		 */
		void SetRelativeMouseMode(bool enabled) { m_keyboardMouseReader.SetRelativeMouseMode(enabled); }

		/**
		 * @brief パッドとキーボードを読み、アクションを今のフレームの値に入れ替える
		 * @details フレームの中で値が変わらないよう、ゲームオブジェクトの更新より前に1回だけ呼ぶ。
		 */
		void Update();

		const ActionSet& GetActions() const { return m_actions; }


	private:
		SdlGamepadReader         m_gamepadReader;
		Win32KeyboardMouseReader m_keyboardMouseReader;
		ActionSet                m_actions;
	};
} // namespace fangEngine::input
