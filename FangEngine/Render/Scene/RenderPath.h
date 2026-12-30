/**
 * @file RenderPath.h
 * @brief メッシュをどのパスで描くかを決める関数と、半透明を描く順の並べ替え
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <span>

#include "Resource/Model/ModelData.h"
#include "RenderScene.h"


namespace fangEngine::render
{
	/**
	 * @brief メッシュを描くパス
	 */
	enum class RenderPath
	{
		None,               // 描かない
		Deferred,           // Gバッファに描き、全画面のライティングで照らす
		ForwardOpaque,      // 不透明のまま、フォワードで描く
		ForwardTransparent, // 後ろの色と混ぜて、フォワードで描く
	};


	/**
	 * @brief メッシュを描くパスを決める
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


	/**
	 * @brief 影を落とすパスか
	 * 半透明は影を落とさない。
	 */
	inline bool IsShadowCaster(RenderPath renderPath)
	{
		return renderPath == RenderPath::Deferred || renderPath == RenderPath::ForwardOpaque;
	}


	/**
	 * @brief あとで描くメッシュ1つ分
	 */
	struct MeshDraw
	{
		RenderObjectId renderObjectId{};
		std::uint32_t  meshIndex{};
		float          distanceSquared{}; // カメラから物の中心まで
	};


	/**
	 * @brief カメラから遠い順に並べる
	 * 同じ距離なら元の順にする。std::stable_sortは毎フレーム一時バッファを確保するため、番号で比べて順を保つ。
	 */
	inline void SortBackToFront(std::span<MeshDraw> meshDraws)
	{
		std::sort(meshDraws.begin(), meshDraws.end(), [](const MeshDraw& a, const MeshDraw& b) {
			if (a.distanceSquared != b.distanceSquared) return a.distanceSquared > b.distanceSquared;
			if (a.renderObjectId != b.renderObjectId) return a.renderObjectId < b.renderObjectId;
			return a.meshIndex < b.meshIndex;
		});
	}
} // namespace fangEngine::render
