/**
 * @file UIScreen.cpp
 * @brief UIの1画面と、そこに置くUIObjectとパーツの実装
 */
#include "UIScreen.h"

#include <algorithm>

#include "Core/Log.h"

#include "Render/UI/UIDrawList.h"


namespace fangEngine::ui
{
	UIObjectList::UIObjectList(core::Memory& memory, UIObject* parent)
		: m_memory(memory)
		, m_parent(parent)
		, m_objects(memory, core::enMemoryCategory_Other, "UI")
	{
	}


	UIObjectList::~UIObjectList() = default;


	UIObject& UIObjectList::Add(std::string_view name)
	{
		m_objects.emplace_back(new (m_memory, core::enMemoryCategory_Other, "UI") UIObject(m_memory, name, m_parent));
		return *m_objects.back();
	}


	UIObject& UIObjectList::Find(std::string_view name) const
	{
		UIObject* found = Search(name);
		if (found == nullptr) {
			const std::wstring text = L"UIObjectが見つかりません: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}
		return *found;
	}


	UIObject* UIObjectList::Search(std::string_view name) const
	{
		// 近い子から先に見るため、子を全部見てから孫へ下りる
		for (const std::unique_ptr<UIObject>& object : m_objects) {
			if (object->GetName() == name) return object.get();
		}
		for (const std::unique_ptr<UIObject>& object : m_objects) {
			if (UIObject* found = object->GetUIObjects().Search(name)) return found;
		}
		return nullptr;
	}




	/*************************************************************/


	UIScreen::UIScreen(core::Memory& memory, int sortOrder, bool isCapturingInput)
		: m_uiObjects(memory, nullptr)
		, m_sortOrder(sortOrder)
		, m_isCapturingInput(isCapturingInput)
	{
	}


	UIScreen::~UIScreen() = default;


	void UIScreen::UpdateRect(const UIRect& backBufferRect, float scale)
	{
		for (const std::unique_ptr<UIObject>& uiObject : m_uiObjects) {
			uiObject->UpdateRect(backBufferRect, scale);
		}
	}


	void UIScreen::Render(render::UIDrawList& drawList) const
	{
		for (const std::unique_ptr<UIObject>& uiObject : m_uiObjects) {
			uiObject->Render(drawList);
		}
	}


	UIObject& UIScreen::AddUIObject(std::string_view name)
	{
		return m_uiObjects.Add(name);
	}


	UIObject& UIScreen::FindUIObject(std::string_view name) const
	{
		return m_uiObjects.Find(name);
	}




	/*************************************************************/


	UIObject::UIObject(core::Memory& memory, std::string_view name, UIObject* parent)
		: m_memory(memory)
		, m_name(name)
		, m_parent(parent)
		, m_uiObjects(memory, this)
		, m_uiParts(memory, core::enMemoryCategory_Other, "UI")
	{
	}


	UIObject::~UIObject() = default;


	void UIObject::UpdateRect(const UIRect& parentRect, float scale)
	{
		// 自分のRectを出してから、それを親としてパーツと子のRectを出す
		m_rect = CalculateRect(m_transform, parentRect, scale);
		for (const std::unique_ptr<IUIParts>& uiParts : m_uiParts) {
			uiParts->UpdateRect(m_rect, scale);
		}
		for (const std::unique_ptr<UIObject>& child : m_uiObjects) {
			child->UpdateRect(m_rect, scale);
		}
	}


	void UIObject::Render(render::UIDrawList& drawList) const
	{
		if (!m_isVisible) return;
		for (const std::unique_ptr<IUIParts>& uiParts : m_uiParts) {
			uiParts->Render(drawList);
		}
		for (const std::unique_ptr<UIObject>& child : m_uiObjects) {
			child->Render(drawList);
		}
	}


	bool UIObject::IsVisibleInHierarchy() const
	{
		for (const UIObject* object = this; object != nullptr; object = object->m_parent) {
			if (!object->m_isVisible) return false;
		}
		return true;
	}


	UIObject& UIObject::AddUIObject(std::string_view name)
	{
		return m_uiObjects.Add(name);
	}


	UIObject& UIObject::FindUIObject(std::string_view name) const
	{
		return m_uiObjects.Find(name);
	}




	/*************************************************************/


	IUIParts::IUIParts()
	{
		m_transform.anchorMin = core::Vector2::ZERO;
		m_transform.anchorMax = core::Vector2::ONE;
	}


	void IUIParts::UpdateRect(const UIRect& ownerRect, float scale)
	{
		m_rect = CalculateRect(m_transform, ownerRect, scale);
	}




	/*************************************************************/


	UIImage::UIImage(const core::Vector4& color, const resource::Texture* texture)
		: m_color(color)
		, m_texture(texture)
	{
	}


	void UIImage::Render(render::UIDrawList& drawList) const
	{
		const UIRect& rect = GetRect();
		render::UIQuad quad;
		quad.type = (m_texture != nullptr) ? render::enUIQuadType_Image : render::enUIQuadType_Solid;
		quad.min = rect.min;
		quad.max = rect.max;
		quad.color = m_color;
		quad.texture = m_texture;
		drawList.AddQuad(quad);
	}




	/*************************************************************/


	UIGauge::UIGauge(const core::Vector4& backgroundColor, const core::Vector4& fillColor)
		: m_backgroundColor(backgroundColor)
		, m_fillColor(fillColor)
	{
	}


	void UIGauge::SetRatio(float ratio)
	{
		m_ratio = std::clamp(ratio, 0.0f, 1.0f);
	}


	void UIGauge::Render(render::UIDrawList& drawList) const
	{
		const UIRect& rect = GetRect();

		// 背景
		render::UIQuad background;
		background.min = rect.min;
		background.max = rect.max;
		background.color = m_backgroundColor;
		drawList.AddQuad(background);

		// 左から割合ぶん
		if (m_ratio <= 0.0f) return;
		render::UIQuad fill;
		fill.min = rect.min;
		fill.max = core::Vector2{ rect.min.x + (rect.max.x - rect.min.x) * m_ratio, rect.max.y };
		fill.color = m_fillColor;
		drawList.AddQuad(fill);
	}
} // namespace fangEngine::ui
