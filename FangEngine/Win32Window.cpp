/**
 * @file Win32Window.cpp
 * @brief Win32のウィンドウの大きさと全画面を扱う関数の実装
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


	bool IsAltEnterPressed(const MSG& message)
	{
		if (message.message != WM_SYSKEYDOWN || message.wParam != VK_RETURN) return false;

		// lParamのビット29はAltを押しているか、ビット30は前のメッセージでもう押していたか
		const bool isAltDown        = (message.lParam & (1 << 29)) != 0;
		const bool isAlreadyPressed = (message.lParam & (1 << 30)) != 0;
		return isAltDown && isAlreadyPressed == false;
	}


	void ToggleBorderlessFullscreen(HWND window, WINDOWPLACEMENT& windowedPlacement)
	{
		const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);

		// 枠があればウィンドウなので、全画面に入る
		if ((style & WS_OVERLAPPEDWINDOW) != 0) {
			// 最大化していたかも戻せるよう、位置をWINDOWPLACEMENTで覚える
			windowedPlacement.length = sizeof(WINDOWPLACEMENT);
			GetWindowPlacement(window, &windowedPlacement);

			MONITORINFO monitorInfo{};
			monitorInfo.cbSize = sizeof(MONITORINFO);
			GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitorInfo);

			SetWindowLongPtrW(window, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
			SetWindowPos(
				window,
				HWND_TOP,
				monitorInfo.rcMonitor.left,
				monitorInfo.rcMonitor.top,
				monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
				monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
				SWP_NOOWNERZORDER | SWP_FRAMECHANGED
			);
			return;
		}

		// 枠を戻し、覚えておいた位置へ戻る
		SetWindowLongPtrW(window, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
		SetWindowPlacement(window, &windowedPlacement);
		SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
	}
} // namespace fangEngine
