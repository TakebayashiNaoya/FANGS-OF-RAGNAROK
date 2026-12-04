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
	 * @details キーボードの入力は前面のウィンドウへ届くため、自分のウィンドウが前面にあるときだけ読む。
	 * マウスの移動はRaw Inputで受け取る。カーソルの位置の差で読むと、Windowsのポインターの速さと加速がかかるため。
	 */
	class Win32KeyboardMouseReader : private core::Noncopyable
	{
	public:
		/**
		 * @brief 固定したカーソルを元に戻す
		 */
		~Win32KeyboardMouseReader();

		/**
		 * @brief マウスの移動をRaw Inputで受け取れるようにする
		 * @param window 入力を受けるウィンドウ
		 * @return 登録できたらtrue、失敗したらfalse
		 */
		bool Initialize(HWND window);

		/**
		 * @brief WM_INPUTならマウスの移動量を溜める
		 * @param message ウィンドウのメッセージ
		 */
		void HandleMessage(const MSG& message);

		/**
		 * @brief カーソルを隠して中央に固定するかを決める
		 * @details 固定していないときはマウスの値を返さない。ImGuiを触ったクリックで攻撃しないため。
		 * @param enabled 固定するならtrue
		 */
		void SetRelativeMouseMode(bool enabled) { m_isRelativeMouseModeRequested = enabled; }

		/**
		 * @brief 今の値を読み、溜めた移動量を0に戻す
		 */
		KeyboardMouseState Read();


	private:
		/**
		 * @brief カーソルを隠して中央に固定する、または元に戻す
		 * @param isRelative 固定するならtrue
		 */
		void UpdateCursor(bool isRelative);


	private:
		HWND          m_window = nullptr;
		core::Vector2 m_accumulatedMouseDelta{};
		bool          m_isRelativeMouseModeRequested = false;
		bool          m_isCursorHidden               = false;
	};
} // namespace fangEngine::input
