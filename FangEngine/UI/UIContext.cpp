/**
 * @file UIContext.cpp
 * @brief UI全体の入口の実装
 */
#include "UIContext.h"

#include "UITransform.h"


namespace fangEngine::ui
{
	UIContext::UIContext(core::Memory& memory, const resource::ResourceManager& resourceManager)
		: m_resourceManager(resourceManager)
		, m_screens(memory)
		, m_drawList(memory)
	{
	}


	void UIContext::Update(float backBufferWidth, float backBufferHeight)
	{
		// スクリーンの開閉
		m_screens.ApplyPendingOperations();

		// OnUpdateがボタンのRectを見られるよう、先に今の大きさで出しておく
		UpdateRects(backBufferWidth, backBufferHeight);

		// 奥のスクリーンから更新する
		for (UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->OnUpdate();
		}

		// OnUpdateで動いた物を反映してから、奥の画面から順に集める
		UpdateRects(backBufferWidth, backBufferHeight);
		m_drawList.Clear();
		for (const UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->Render(m_drawList);
		}
	}


	void UIContext::UpdateRects(float backBufferWidth, float backBufferHeight)
	{
		const UIRect backBufferRect{ core::Vector2::ZERO, core::Vector2{ backBufferWidth, backBufferHeight } };
		const float scale = CalculateUIScale(backBufferHeight);
		for (UIScreen* screen : m_screens.GetOpenScreens()) {
			screen->UpdateRect(backBufferRect, scale);
		}
	}
} // namespace fangEngine::ui
