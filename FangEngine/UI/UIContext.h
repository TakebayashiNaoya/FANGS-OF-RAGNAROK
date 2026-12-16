/**
 * @file UIContext.h
 * @brief UI全体の入口。画面の開け閉めと、描くQuadの収集を毎フレーム回す
 */
#pragma once
#include "Core/Noncopyable.h"
#include "Render/UI/UIDrawList.h"
#include "Screen/UIScreenManager.h"


namespace fangEngine::ui
{
	/**
	 * @brief UI全体の入口
	 * 持ち主: Application
	 * 持つもの: UIScreenManager、render::UIDrawList
	 */
	class UIContext : private core::Noncopyable
	{
	public:
		explicit UIContext(core::Memory& memory);

		/**
		 * @brief 予約した開く・閉じるを反映し、開いている画面を更新して、描くQuadを集め直す
		 */
		void Update(float backBufferWidth, float backBufferHeight);

		UIScreenManager& Screens() { return m_screens; }
		const render::UIDrawList& GetDrawList() const { return m_drawList; }

		/** @brief いちばん手前の画面がゲームの入力を止めるか */
		bool IsCapturingInput() const { return m_screens.IsCapturingInput(); }


	private:
		/** @brief 開いている画面のRectを、描き先の大きさから出し直す */
		void UpdateRects(float backBufferWidth, float backBufferHeight);


	private:
		// 管理対象
		UIScreenManager		m_screens;
		render::UIDrawList	m_drawList;
	};
} // namespace fangEngine::ui
