/**
 * @file UIObject.h
 * @brief 画面に置くUIの1つ。四角と部品と子を持つ
 */
#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "IUIComponent.h"
#include "UIRect.h"
#include "UITransform.h"


namespace fangEngine::render
{
	class UIDrawList;
}


namespace fangEngine::ui
{
	/**
	 * @brief 画面に置くUIの1つ
	 * @details 部品は足した順に、同じ四角へ描く。
	 * 四角からずらして置きたい物は子にする。
	 * 子は親の四角を親として置き方を計算し、親の後に描く。
	 */
	class UIObject final : public core::MemoryObject, private core::Noncopyable
	{
	public:
		UIObject(core::Memory& memory, std::string_view name);
		~UIObject();
		void UpdateRect(const UIRect& parentRect, float scale);
		void Render(float scale, render::UIDrawList& drawList) const;

		const std::string& GetName() const { return m_name; }
		UITransform& GetTransform() { return m_transform; }
		const UIRect& GetRect() const { return m_rect; } // 前のUpdateRectで出した四角。バックバッファのピクセル
		void SetVisible(bool isVisible) { m_isVisible = isVisible; }
		bool IsVisible() const { return m_isVisible; }

		/**
		 * @brief 子の追加と検索
		 */
		UIObject& AddChild(std::string_view name);
		UIObject& FindChild(std::string_view name) const;

		/**
		 * @brief 部品の追加と検索
		 * @tparam T IUIComponentの派生クラス
		 */
		template <typename T, typename... Args> T& AddComponent(Args&&... args);
		template <typename T> T* GetComponent() const;


	private:
		UIObject* SearchChild(std::string_view name) const; // 子と孫から探す。なければnullptr


	private:
		core::Memory& m_memory;
		std::string   m_name;
		UITransform   m_transform;
		UIRect        m_rect;
		bool          m_isVisible = true;

		core::Vector<std::unique_ptr<UIObject>>     m_children;		// 子（HealthBar、Panelなど）
		core::Vector<std::unique_ptr<IUIComponent>> m_components;	// 描く部品（UIGauge、UIImageなど）
	};


	template <typename T, typename... Args> T& UIObject::AddComponent(Args&&... args)
	{
		static_assert(std::is_base_of_v<IUIComponent, T>, "IUIComponentの派生クラスを指定してください");
		std::unique_ptr<IUIComponent> component(new (m_memory, core::enMemoryCategory_Other, "UI") T(std::forward<Args>(args)...));
		T* ptr = static_cast<T*>(component.get());
		component->m_owner = this;
		m_components.push_back(std::move(component));
		return *ptr;
	}


	template <typename T> T* UIObject::GetComponent() const
	{
		static_assert(std::is_base_of_v<IUIComponent, T>, "IUIComponentの派生クラスを指定してください");
		for (const std::unique_ptr<IUIComponent>& component : m_components) {
			if (T* found = dynamic_cast<T*>(component.get())) return found;
		}
		return nullptr;
	}
} // namespace fangEngine::ui
