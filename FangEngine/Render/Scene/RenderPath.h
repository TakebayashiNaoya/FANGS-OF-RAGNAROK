/**
 * @file RenderPath.h
 * @brief メッシュをどの道で描くかを決める関数
 */
#pragma once
#include "Resource/Model/ModelData.h"


namespace fangEngine::render
{
	/**
	 * @brief メッシュを描く道
	 */
	enum class RenderPath
	{
		None,               // 描かない
		Deferred,           // Gバッファに描き、全画面のライティングで照らす
		ForwardOpaque,      // 不透明のまま、フォワードで描く
		ForwardTransparent, // 後ろの色と混ぜて、フォワードで描く
	};


	/**
	 * @brief メッシュを描く道を決める
	 * @param isVisible 物が見えているか
	 * @param alphaMode メッシュのアルファモード
	 * @param isForwardRendering 物がフォワードで描くと決めたか
	 */
	inline RenderPath SelectRenderPath(bool isVisible, resource::AlphaMode alphaMode, bool isForwardRendering)
	{
		if (isVisible == false) return RenderPath::None;
		if (alphaMode == resource::AlphaMode::Blend) return RenderPath::ForwardTransparent;
		if (isForwardRendering) return RenderPath::ForwardOpaque;
		return RenderPath::Deferred;
	}
} // namespace fangEngine::render
