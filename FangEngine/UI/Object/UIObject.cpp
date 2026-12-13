/**
 * @file UIObject.cpp
 * @brief 画面に置くUIの1つの実装
 */
#include "UIObject.h"
#include "Core/Log.h"


namespace fangEngine::ui
{
	UIObject::UIObject(core::Memory& memory, std::string_view name)
		: m_memory(memory)
		, m_name(name)
		, m_children(memory, core::enMemoryCategory_Other, "UI")
		, m_components(memory, core::enMemoryCategory_Other, "UI")
	{
	}


	UIObject::~UIObject() = default;


	void UIObject::UpdateRect(const UIRect& parentRect, float scale)
	{
		m_rect = CalculateRect(m_transform, parentRect, scale);
		for (const std::unique_ptr<UIObject>& child : m_children) {
			child->UpdateRect(m_rect, scale);
		}
	}


	void UIObject::Render(float scale, render::UIDrawList& drawList) const
	{
		if (!m_isVisible) return;

		// 部品を足した順に同じ四角へ描き、そのあと子を描く
		for (const std::unique_ptr<IUIComponent>& component : m_components) {
			component->Render(m_rect, scale, drawList);
		}
		for (const std::unique_ptr<UIObject>& child : m_children) {
			child->Render(scale, drawList);
		}
	}


	UIObject& UIObject::AddChild(std::string_view name)
	{
		m_children.emplace_back(new (m_memory, core::enMemoryCategory_Other, "UI") UIObject(m_memory, name));
		return *m_children.back();
	}


	UIObject& UIObject::FindChild(std::string_view name) const
	{
		UIObject* found = SearchChild(name);
		if (found == nullptr) {
			const std::wstring text = L"UIの子が見つかりません: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}
		return *found;
	}


	UIObject* UIObject::SearchChild(std::string_view name) const
	{
		// 近い子から先に見るため、子を全部見てから孫へ下りる
		for (const std::unique_ptr<UIObject>& child : m_children) {
			if (child->m_name == name) return child.get();
		}
		for (const std::unique_ptr<UIObject>& child : m_children) {
			if (UIObject* found = child->SearchChild(name)) return found;
		}
		return nullptr;
	}
} // namespace fangEngine::ui
