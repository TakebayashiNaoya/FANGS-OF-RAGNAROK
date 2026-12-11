/**
 * @file InputManager.h
 * @brief パッドとキーボードを読み、アクションに直すクラス
 */
#pragma once
#include "Core/Noncopyable.h"
#include <Windows.h>
#include "Input/Gamepad/SdlGamepadReader.h"
#include "Input/KeyboardMouse/Win32KeyboardMouseReader.h"
#include "Input/Action/ActionSet.h"


namespace fangEngine::input
{
	/**
	 * @brief パッドとキーボードを読み、アクションに直すクラス
	 */
	class InputManager : private core::Noncopyable
	{
	public:
		void Initialize(HWND window, core::Memory& memory);
		void Update();

		/** @brief マウスの移動を受け取る */
		void HandleMessage(const MSG& message) { m_keyboardMouseReader.HandleMessage(message); }

		void SetRelativeMouseMode(bool enabled) { m_keyboardMouseReader.SetRelativeMouseMode(enabled); }
		const ActionSet& GetActions() const { return m_actions; }


	private:
		SdlGamepadReader         m_gamepadReader;
		Win32KeyboardMouseReader m_keyboardMouseReader;
		ActionSet                m_actions;
	};
} // namespace fangEngine::input
