/**
 * @file UIContext.cpp
 * @brief UI全体の入口の実装
 */
#include "UIContext.h"
#include "Object/UITransform.h"


namespace fangEngine::ui
{
	UIContext::UIContext(core::Memory& memory)
		: m_screens(memory)
		, m_drawList(memory)
	{
	}


	void UIContext::Update(float backBufferWidth, float backBufferHeight)
	{
		// 開く・閉じるはここでだけ起こす
		m_screens.ApplyPendingOperations();

		// OnUpdateがボタンの四角を見られるよう、先に今の大きさで出しておく
		UpdateRects(backBufferWidth, backBufferHeight);

		// 奥の画面から更新する
		for (UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->OnUpdate();
		}

		// OnUpdateで動いた物を反映してから、奥の画面から順に集める
		UpdateRects(backBufferWidth, backBufferHeight);
		const float scale = CalculateUIScale(backBufferHeight);
		m_drawList.Clear();
		for (const UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->GetRoot().Render(scale, m_drawList);
		}
	}


	void UIContext::UpdateRects(float backBufferWidth, float backBufferHeight)
	{
		const UIRect backBufferRect{ core::Vector2::ZERO, core::Vector2{ backBufferWidth, backBufferHeight } };
		const float scale = CalculateUIScale(backBufferHeight);
		for (UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->GetRoot().UpdateRect(backBufferRect, scale);
		}
	}
} // namespace fangEngine::ui
