/**
 * @file Win32Window.h
 * @brief Win32のウィンドウの大きさを扱う関数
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
} // namespace fangEngine
