/**
 * @file KeyboardMouseState.h
 * @brief 1フレーム分のキーボードとマウスの値をまとめたファイル
 */
#pragma once
#include <array>
#include "Core/Math/Vector.h"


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
	 * @brief 読むマウスのボタンの番号
	 */
	enum EnMouseButton
	{
		enMouseButton_Left,
		enMouseButton_Right,
		enMouseButton_Middle,
		enMouseButton_Num
	};

	/**
	 * @brief 1フレーム分のキーボードとマウスの値。ウィンドウが前面にないときは全部が既定値
	 * @details マウスはカーソルを固定しているときだけ値が入る。
	 */
	struct KeyboardMouseState
	{
		std::array<bool, enKeyboardKey_Num> keys{};
		std::array<bool, enMouseButton_Num> mouseButtons{};
		core::Vector2                       mouseDelta{}; // このフレームに動いた量(マウスのカウント)。右と上が+
	};
} // namespace fangEngine::input
