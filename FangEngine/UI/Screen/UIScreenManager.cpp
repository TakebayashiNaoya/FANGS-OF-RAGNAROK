/**
 * @file UIScreenManager.cpp
 * @brief UIの画面を重なる順に並べるクラスの実装
 */
#include "UIScreenManager.h"
#include <algorithm>


namespace fangEngine::ui
{
	UIScreenManager::UIScreenManager(core::Memory& memory)
		: m_memory(memory)
		, m_screens(memory, core::enMemoryCategory_Other, "UI")
		, m_openScreens(memory, core::enMemoryCategory_Other, "UI")
		, m_pendingOperations(memory, core::enMemoryCategory_Other, "UI")
		, m_applyingOperations(memory, core::enMemoryCategory_Other, "UI")
	{
	}


	UIScreenManager::~UIScreenManager() = default;


	void UIScreenManager::ApplyPendingOperations()
	{
		// 反映中に予約された物が混ざらないよう、今ある予約だけを取り出す
		m_applyingOperations.swap(m_pendingOperations);

		for (const PendingOperation& pending : m_applyingOperations) {
			switch (pending.operation)
			{
			case enScreenOperation_Open:
				OpenNow(*pending.screen);
				break;
			case enScreenOperation_Close:
				CloseNow(*pending.screen);
				break;
			}
		}
		m_applyingOperations.clear();
	}


	bool UIScreenManager::IsCapturingInput() const
	{
		if (m_openScreens.empty()) return false;
		return m_openScreens.back()->IsCapturingInput();
	}


	void UIScreenManager::CheckSortOrder(const UIScreen& screen) const
	{
		// 同じ数だと、どちらが手前か決まらない
		for (const std::unique_ptr<UIScreen>& registered : m_screens) {
			if (registered->GetSortOrder() == screen.GetSortOrder()) {
				const std::wstring text = L"同じsortOrderの画面を2つ登録しています: " + std::to_wstring(screen.GetSortOrder());
				core::Fatal(text.c_str());
			}
		}
	}


	bool UIScreenManager::IsOpen(const UIScreen& screen) const
	{
		return std::find(m_openScreens.begin(), m_openScreens.end(), &screen) != m_openScreens.end();
	}


	void UIScreenManager::OpenNow(UIScreen& screen)
	{
		if (IsOpen(screen)) core::Fatal(L"開いている画面をもう一度開こうとしています。");

		// いちばん手前に来るなら、今いちばん手前の画面を止める
		const bool isFront = m_openScreens.empty() || m_openScreens.back()->GetSortOrder() < screen.GetSortOrder();
		if (isFront && !m_openScreens.empty()) m_openScreens.back()->OnPause();

		// sortOrderの小さい順を保つ位置に入れる
		auto position = std::find_if(m_openScreens.begin(), m_openScreens.end(), [&screen](const UIScreen* open) {
			return open->GetSortOrder() > screen.GetSortOrder();
		});
		m_openScreens.insert(position, &screen);
		screen.OnOpen();
	}


	void UIScreenManager::CloseNow(UIScreen& screen)
	{
		if (!IsOpen(screen)) core::Fatal(L"開いていない画面を閉じようとしています。");

		// いちばん手前が閉じたなら、次に手前になった画面を再び動かす
		const bool wasFront = m_openScreens.back() == &screen;
		screen.OnClose();
		m_openScreens.erase(std::find(m_openScreens.begin(), m_openScreens.end(), &screen));
		if (wasFront && !m_openScreens.empty()) m_openScreens.back()->OnResume();
	}
} // namespace fangEngine::ui
