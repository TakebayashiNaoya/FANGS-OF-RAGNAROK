/**
 * @file Win32Window.cpp
 * @brief Win32のウィンドウの大きさを扱う関数の実装
 */
#include "Win32Window.h"


namespace fangEngine
{
	void SetClientSize(HWND window, int width, int height)
	{
		const DWORD style         = static_cast<DWORD>(GetWindowLongPtrW(window, GWL_STYLE));
		const DWORD extendedStyle = static_cast<DWORD>(GetWindowLongPtrW(window, GWL_EXSTYLE));

		RECT windowRectangle{ 0, 0, width, height };
		AdjustWindowRectExForDpi(&windowRectangle, style, FALSE, extendedStyle, GetDpiForWindow(window));

		SetWindowPos(
			window,
			nullptr,
			0,
			0,
			windowRectangle.right - windowRectangle.left,
			windowRectangle.bottom - windowRectangle.top,
			SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE
		);
	}
} // namespace fangEngine
