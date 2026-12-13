/**
 * @file UIScreen.h
 * @brief UIの1画面の基底クラス
 */
#pragma once
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "UI/Object/UIObject.h"


namespace fangEngine::ui
{
	/**
	 * @brief UIの1画面
	 */
	class UIScreen : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param sortOrder 重なる順。大きいほど手前。画面ごとに違う数にする
		 * @param isCapturingInput いちばん手前にある間、ゲームの入力を止めてUIが受けるか。メニューはtrue、ゲーム中のHPバーなどはfalse
		 */
		UIScreen(core::Memory& memory, int sortOrder, bool isCapturingInput);
		virtual ~UIScreen() = default;

		/**
		 * @brief 開いている間、毎フレーム呼ばれる
		 * @details 手前に別の画面が開いていても呼ばれる。
		 */
		virtual void OnUpdate() {}

		/**
		 * @brief 開いたときと閉じたとき
		 */
		virtual void OnOpen() {}
		virtual void OnClose() {}

		/**
		 * @brief 手前に別の画面が開いたときと、その画面が閉じて再びいちばん手前になったとき
		 */
		virtual void OnPause() {}
		virtual void OnResume() {}

		UIObject& GetRoot() { return m_root; }
		const UIObject& GetRoot() const { return m_root; }
		int GetSortOrder() const { return m_sortOrder; }
		bool IsCapturingInput() const { return m_isCapturingInput; }


	private:
		UIObject m_root;
		int      m_sortOrder;
		bool     m_isCapturingInput;
	};
} // namespace fangEngine::ui
