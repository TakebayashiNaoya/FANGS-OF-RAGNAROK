/**
 * @file UIImage.h
 * @brief 四角を色かテクスチャで塗る部品
 */
#pragma once
#include "Core/Math/Vector.h"
#include "UI/Object/IUIComponent.h"


namespace fangEngine::resource
{
	class Texture;
}


namespace fangEngine::ui
{
	/**
	 * @brief 持ち主の四角を塗る部品
	 * @details テクスチャがなければ色だけで塗り、あればテクスチャに色を掛ける。
	 * 色はsRGBの値。
	 */
	class UIImage final : public IUIComponent
	{
	public:
		explicit UIImage(const core::Vector4& color = core::Vector4::ONE, const resource::Texture* texture = nullptr);

		void SetColor(const core::Vector4& color) { m_color = color; }
		const core::Vector4& GetColor() const { return m_color; }
		void SetTexture(const resource::Texture* texture) { m_texture = texture; }

		void Render(const UIRect& rect, float scale, render::UIDrawList& drawList) const override;


	private:
		core::Vector4            m_color;
		const resource::Texture* m_texture;
	};
} // namespace fangEngine::ui
