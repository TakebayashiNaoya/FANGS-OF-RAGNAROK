/**
 * @file Win32KeyboardMouseReader.cpp
 * @brief Win32でキーボードとマウスを読むクラスの実装
 */
#include "Win32KeyboardMouseReader.h"
#include <iterator>
#include "Input/KeyboardMouseState.h"


namespace fangEngine::input
{
	namespace
	{
		// EnKeyboardKeyの順に並べた、仮想キーコード
		constexpr int KEY_TABLE[] = {
			'W',
			'A',
			'S',
			'D',
			VK_UP,
			VK_DOWN,
			VK_LEFT,
			VK_RIGHT,
			VK_SPACE,
			'Q',
		};
		static_assert(std::size(KEY_TABLE) == enKeyboardKey_Num, "KEY_TABLEの数をEnKeyboardKeyに合わせる");

		bool IsKeyDown(int virtualKey)
		{
			// 最上位のビットが、今押しているか
			return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
		}
	}


	void Win32KeyboardMouseReader::Initialize(HWND window)
	{
		m_window = window;
	}


	KeyboardMouseState Win32KeyboardMouseReader::Read() const
	{
		KeyboardMouseState state{};

		// GetAsyncKeyStateは裏のウィンドウでも押したキーを返すため、ほかのアプリで打った文字で動かないようにする
		if (GetForegroundWindow() != m_window) return state;

		for (int key = 0; key < enKeyboardKey_Num; key++) {
			state.keys[key] = IsKeyDown(KEY_TABLE[key]);
		}
		return state;
	}
} // namespace fangEngine::input
