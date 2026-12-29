/**
 * @file Win32KeyboardMouseReader.cpp
 * @brief Win32でキーボードとマウスを読むクラスの実装
 */
#include "Win32KeyboardMouseReader.h"

#include <iterator>

#include "Core/Log.h"

#include "Input/KeyboardMouse/KeyboardMouseState.h"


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
			VK_RETURN,
		};
		static_assert(std::size(KEY_TABLE) == enKeyboardKey_Num, "KEY_TABLEの数をEnKeyboardKeyに合わせる");

		// EnMouseButtonの順に並べた、仮想キーコード
		constexpr int MOUSE_BUTTON_TABLE[] = {
			VK_LBUTTON,
			VK_RBUTTON,
			VK_MBUTTON,
		};
		static_assert(std::size(MOUSE_BUTTON_TABLE) == enMouseButton_Num, "MOUSE_BUTTON_TABLEの数をEnMouseButtonに合わせる");

		// Raw Inputでマウスを指す番号(HIDの決まり)
		constexpr USHORT HID_USAGE_PAGE_GENERIC = 0x01;
		constexpr USHORT HID_USAGE_GENERIC_MOUSE = 0x02;

		bool IsKeyDown(int virtualKey)
		{
			// 最上位のビットが、今押しているか
			return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
		}
	}


	Win32KeyboardMouseReader::~Win32KeyboardMouseReader()
	{
		UpdateCursor(false);
	}


	void Win32KeyboardMouseReader::Initialize(HWND window)
	{
		m_window = window;

		// RIDEV_NOLEGACYは付けない。ImGuiがWM_MOUSEMOVEとクリックのメッセージを使うため。
		RAWINPUTDEVICE device{};
		device.usUsagePage = HID_USAGE_PAGE_GENERIC;
		device.usUsage     = HID_USAGE_GENERIC_MOUSE;
		device.hwndTarget  = window;
		if (RegisterRawInputDevices(&device, 1, sizeof(device)) == FALSE) {
			core::Fatal(L"マウスのRaw Inputの登録に失敗しました。");
		}
	}


	void Win32KeyboardMouseReader::HandleMessage(const MSG& message)
	{
		// 枠やタイトルバーのクリックはWM_NCLBUTTONDOWNで届くため、ここに来るのは描く領域の中だけ
		if (message.message == WM_LBUTTONDOWN && message.hwnd == m_window) {
			m_isClickedInWindow = true;
			return;
		}
		if (message.message != WM_INPUT) return;

		RAWINPUT rawInput{};
		UINT     size = sizeof(rawInput);
		if (GetRawInputData(reinterpret_cast<HRAWINPUT>(message.lParam), RID_INPUT, &rawInput, &size, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1)) return;
		if (rawInput.header.dwType != RIM_TYPEMOUSE) return;

		// リモートデスクトップなどは移動量でなく画面の位置で届くため、捨てる
		if ((rawInput.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0) return;

		// Windowsは下が+のため、上を+にそろえる
		m_accumulatedMouseDelta.x += static_cast<float>(rawInput.data.mouse.lLastX);
		m_accumulatedMouseDelta.y -= static_cast<float>(rawInput.data.mouse.lLastY);
	}


	void Win32KeyboardMouseReader::SetRelativeMouseMode(bool enabled)
	{
		if (enabled && m_isRelativeMouseModeRequested == false) {
			m_isCaptured = true;
		}
		m_isRelativeMouseModeRequested = enabled;
	}


	KeyboardMouseState Win32KeyboardMouseReader::Read()
	{
		KeyboardMouseState state{};

		// 一般のゲームと同じく、ほかのウィンドウへ移ったら外し、戻っただけでは固定しない
		// 起動したときに裏にいた場合は、前面に来たらそのまま固定するため、前面から外れた瞬間だけを見る
		const bool isForeground = GetForegroundWindow() == m_window;
		if (m_wasForeground && isForeground == false) {
			m_isCaptured = false;
		}
		m_wasForeground = isForeground;
		if (isForeground && m_isRelativeMouseModeRequested && m_isCaptured == false && m_isClickedInWindow) {
			m_isCaptured             = true;
			m_isIgnoringMouseButtons = true;
		}
		m_isClickedInWindow = false;

		const bool isRelative = isForeground && m_isRelativeMouseModeRequested && m_isCaptured;
		UpdateCursor(isRelative);

		// 固定していない間に動かした分を、固定した瞬間に回さないため、毎フレーム0に戻す
		const core::Vector2 mouseDelta = m_accumulatedMouseDelta;
		m_accumulatedMouseDelta        = core::Vector2::ZERO;

		// GetAsyncKeyStateは裏のウィンドウでも押したキーを返すため、ほかのアプリで打った文字で動かないようにする
		if (isForeground == false) return state;

		for (int key = 0; key < enKeyboardKey_Num; key++) {
			state.keys[key] = IsKeyDown(KEY_TABLE[key]);
		}

		// Alt+Enterは全画面の切り替えに使うため、決定として読まない
		state.keys[enKeyboardKey_Enter] = state.keys[enKeyboardKey_Enter] && IsKeyDown(VK_MENU) == false;

		if (isRelative) {
			bool isAnyButtonDown = false;
			for (int button = 0; button < enMouseButton_Num; button++) {
				state.mouseButtons[button] = IsKeyDown(MOUSE_BUTTON_TABLE[button]);
				isAnyButtonDown            = isAnyButtonDown || state.mouseButtons[button];
			}
			if (m_isIgnoringMouseButtons) {
				if (isAnyButtonDown) {
					state.mouseButtons.fill(false);
				}
				else {
					m_isIgnoringMouseButtons = false;
				}
			}
			state.mouseDelta = mouseDelta;
		}
		return state;
	}


	void Win32KeyboardMouseReader::UpdateCursor(bool isRelative)
	{
		if (isRelative == false) {
			if (m_isCursorHidden) {
				ShowCursor(TRUE);
				ClipCursor(nullptr);
				m_isCursorHidden = false;
			}
			return;
		}

		// ShowCursorは呼んだ回数を数えるため、切り替わるときだけ呼ぶ
		if (m_isCursorHidden == false) {
			ShowCursor(FALSE);
			m_isCursorHidden = true;
		}

		// ウィンドウが動いたり、ほかのアプリが固定を外したりするため、毎フレーム掛け直す
		RECT  clientRect{};
		GetClientRect(m_window, &clientRect);
		POINT center{ (clientRect.left + clientRect.right) / 2, (clientRect.top + clientRect.bottom) / 2 };
		ClientToScreen(m_window, &center);
		const RECT clipRect{ center.x, center.y, center.x + 1, center.y + 1 };
		ClipCursor(&clipRect);
	}
} // namespace fangEngine::input
