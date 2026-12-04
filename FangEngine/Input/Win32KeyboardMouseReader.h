/**
 * @file Win32KeyboardMouseReader.h
 * @brief Win32でキーボードとマウスを読むクラス
 */
#pragma once
#include <Windows.h>
#include "Core/Noncopyable.h"


namespace fangEngine::input
{
	// 前方宣言
	struct KeyboardMouseState;


	/**
	 * @brief Win32でPC版のキーボードとマウスを読むクラス
	 * @details キーボードの入力は前面のウィンドウへ届くため、自分のウィンドウが前面にあるときだけ読む。
	 */
	class Win32KeyboardMouseReader : private core::Noncopyable
	{
	public:
		/**
		 * @param window 入力を受けるウィンドウ
		 */
		void Initialize(HWND window);

		KeyboardMouseState Read() const;


	private:
		HWND m_window = nullptr;
	};
} // namespace fangEngine::input
