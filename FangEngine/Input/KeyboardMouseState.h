/**
 * @file KeyboardMouseState.h
 * @brief 1フレーム分のキーボードとマウスの値をまとめたファイル
 */
#pragma once
#include <array>


namespace fangEngine::input
{
	/**
	 * @brief 読むキーの番号
	 * @details 割り当てに使うキーだけを並べる。
	 */
	enum EnKeyboardKey
	{
		enKeyboardKey_W,
		enKeyboardKey_A,
		enKeyboardKey_S,
		enKeyboardKey_D,
		enKeyboardKey_Up,
		enKeyboardKey_Down,
		enKeyboardKey_Left,
		enKeyboardKey_Right,
		enKeyboardKey_Space,
		enKeyboardKey_Q,
		enKeyboardKey_Num
	};

	/**
	 * @brief 1フレーム分のキーボードとマウスの値。ウィンドウが前面にないときは全部が既定値
	 */
	struct KeyboardMouseState
	{
		std::array<bool, enKeyboardKey_Num> keys{};
	};
} // namespace fangEngine::input
