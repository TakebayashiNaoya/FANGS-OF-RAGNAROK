/**
 * @file Win32KeyboardMouseReader.h
 * @brief Win32でキーボードとマウスを読むクラス
 */
#pragma once
#include <Windows.h>
#include "Core/Noncopyable.h"
#include "Core/Math/Vector.h"


namespace fangEngine::input
{
	// 前方宣言
	struct KeyboardMouseState;


	/**
	 * @brief Win32でPC版のキーボードとマウスを読むクラス
	 */
	class Win32KeyboardMouseReader : private core::Noncopyable
	{
	public:
		~Win32KeyboardMouseReader();
		void Initialize(HWND window);

		/** @brief WM_INPUTならマウスの移動量を溜め、ウィンドウの中のクリックを覚える */
		void HandleMessage(const MSG& message);

		/** @brief 今の値を読み、溜めた移動量を0に戻す */
		KeyboardMouseState Read();

		/** @brief 頼まれていない状態から頼まれたときは、クリックを待たずにすぐ固定する */
		void SetRelativeMouseMode(bool enabled);


	private:
		/** @brief カーソルを隠して中央に固定する、または元に戻す */
		void UpdateCursor(bool isRelative);


	private:
		HWND          m_window = nullptr;
		core::Vector2 m_accumulatedMouseDelta{};
		bool          m_isRelativeMouseModeRequested = false;
		bool          m_isCaptured                   = false; // ほかのウィンドウへ移ると外れ、ウィンドウの中をクリックすると戻る
		bool          m_isClickedInWindow            = false; // 前のReadのあとに、ウィンドウの中で左クリックされたか
		bool          m_wasForeground                = false;
		bool          m_isIgnoringMouseButtons       = false; // 固定に使ったクリックを、離すまで攻撃にしないため
		bool          m_isCursorHidden               = false;
	};
} // namespace fangEngine::input
