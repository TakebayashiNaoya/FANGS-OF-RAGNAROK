/**
 * @file UIImage.cpp
 * @brief 四角を色かテクスチャで塗る部品の実装
 */
#include "UIImage.h"
#include "Render/UI/UIDrawList.h"


namespace fangEngine::ui
{
	UIImage::UIImage(const core::Vector4& color, const resource::Texture* texture)
		: m_color(color)
		, m_texture(texture)
	{
	}


	void UIImage::Render(const UIRect& rect, float scale, render::UIDrawList& drawList) const
	{
		render::UIQuad quad;
		quad.type = (m_texture != nullptr) ? render::enUIQuadType_Image : render::enUIQuadType_Solid;
		quad.min = rect.min;
		quad.max = rect.max;
		quad.color = m_color;
		quad.texture = m_texture;
		drawList.AddQuad(quad);
	}
} // namespace fangEngine::ui
