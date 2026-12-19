/**
 * @file Win32Window.h
 * @brief Win32のウィンドウの大きさと全画面を扱う関数
 */
#pragma once
#include <Windows.h>


namespace fangEngine
{
	/**
	 * @brief 描く領域がこの大きさになるように、外枠の大きさを変える。位置は変えない。
	 * 枠の厚みはモニターのDPIで変わるため、ウィンドウを作った後に呼ぶ。
	 */
	void SetClientSize(HWND window, int width, int height);

	/** @brief Alt+Enterを押した瞬間のメッセージか。押しっぱなしの繰り返しはfalse。 */
	bool IsAltEnterPressed(const MSG& message);

	/**
	 * @brief 枠なしの全画面とウィンドウを切り替える
	 * @param windowedPlacement 全画面に入るときにウィンドウの位置を書き、戻るときに読む
	 */
	void ToggleBorderlessFullscreen(HWND window, WINDOWPLACEMENT& windowedPlacement);
} // namespace fangEngine
