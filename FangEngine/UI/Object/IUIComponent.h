/**
 * @file IUIComponent.h
 * @brief UIObjectに付ける部品の基底クラス
 */
#pragma once
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "UIRect.h"


namespace fangEngine::render
{
	class UIDrawList;
}


namespace fangEngine::ui
{
	class UIObject;


	/**
	 * @brief UIObjectに付ける部品
	 * @details 描く部品はRenderをオーバーライドし、持ち主の四角に描く。
	 * ボタンのように描かない部品は、Renderをそのままにする。
	 */
	class IUIComponent : public core::MemoryObject, private core::Noncopyable
	{
	public:
		virtual ~IUIComponent() = default;

		/**
		 * @brief 持ち主の四角に描く四角を、描く順に足す
		 * @param scale 基準の高さからバックバッファへの倍率。字の大きさに使う
		 */
		virtual void Render(const UIRect& rect, float scale, render::UIDrawList& drawList) const {}

		UIObject& GetOwner() const { return *m_owner; }


	private:
		friend class UIObject;

		// UIObject::AddComponentが作った直後に入れる
		UIObject* m_owner = nullptr;
	};
} // namespace fangEngine::ui
