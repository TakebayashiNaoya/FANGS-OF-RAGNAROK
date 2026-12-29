/**
 * @file UIBatch.h
 * @brief UIのQuadを頂点とドローの切れ目に直す関数
 */
#pragma once
#include <cstdint>

#include "Core/Math/Vector.h"
#include "Core/Memory/StlAllocator.h"

#include "UIQuad.h"


namespace fangEngine::render
{
	constexpr std::uint32_t UI_VERTEX_COUNT_PER_QUAD = 6; // インデックスを使わず、三角形2つで描く


	/** @brief UIPassの頂点。位置はCPUでNDCに直してから渡す */
	struct UIVertex
	{
		core::Vector2	position;
		core::Vector2	uv;
		core::Vector4	color;
	};


	/** @brief 1回のドローで描く頂点の範囲 */
	struct UIBatch
	{
		EnUIQuadType				type		= enUIQuadType_Solid;
		const resource::Texture*	texture		= nullptr;
		std::uint32_t				startVertex	= 0;
		std::uint32_t				vertexCount	= 0;
	};


	/** @brief Quadを1つにつき6頂点ずつ、並べた順にverticesへ書く */
	void BuildUIVertices(const core::Vector<UIQuad>& quads, float backBufferWidth, float backBufferHeight, UIVertex* vertices);

	/**
	 * @brief 種類とテクスチャが同じQuadの連続を1つのドローにまとめる
	 * 並べた順が描く順のため、順は入れ替えない。
	 */
	void BuildUIBatches(const core::Vector<UIQuad>& quads, core::Vector<UIBatch>& batches);
} // namespace fangEngine::render
