/**
 * @file UIBatch.cpp
 * @brief UIのQuadを頂点とドローの切れ目に直す関数の実装
 */
#include "UIBatch.h"


namespace fangEngine::render
{
	namespace
	{
		// ピクセル(原点は左上、下が+)をNDC(原点は中央、上が+)に直す
		core::Vector2 PixelToNdc(const core::Vector2& pixel, float backBufferWidth, float backBufferHeight)
		{
			return core::Vector2(pixel.x / backBufferWidth * 2.0f - 1.0f, 1.0f - pixel.y / backBufferHeight * 2.0f);
		}
	} // namespace


	void BuildUIVertices(const core::Vector<UIQuad>& quads, float backBufferWidth, float backBufferHeight, UIVertex* vertices)
	{
		for (const UIQuad& quad : quads)
		{
			const core::Vector2 minimum = PixelToNdc(quad.min, backBufferWidth, backBufferHeight);
			const core::Vector2 maximum = PixelToNdc(quad.max, backBufferWidth, backBufferHeight);

			const UIVertex topLeft{ minimum, quad.uvMin, quad.color };
			const UIVertex topRight{ core::Vector2(maximum.x, minimum.y), core::Vector2(quad.uvMax.x, quad.uvMin.y), quad.color };
			const UIVertex bottomLeft{ core::Vector2(minimum.x, maximum.y), core::Vector2(quad.uvMin.x, quad.uvMax.y), quad.color };
			const UIVertex bottomRight{ maximum, quad.uvMax, quad.color };

			*vertices++ = topLeft;
			*vertices++ = topRight;
			*vertices++ = bottomLeft;
			*vertices++ = topRight;
			*vertices++ = bottomRight;
			*vertices++ = bottomLeft;
		}
	}


	void BuildUIBatches(const core::Vector<UIQuad>& quads, core::Vector<UIBatch>& batches)
	{
		batches.clear();

		std::uint32_t startVertex = 0;
		for (const UIQuad& quad : quads)
		{
			// Solidはテクスチャを読まないため、テクスチャの違いでは切らない
			const resource::Texture* texture = quad.texture;
			if (quad.type == enUIQuadType_Solid) {
				texture = nullptr;
			}

			const bool isSameAsLast = batches.empty() == false && batches.back().type == quad.type && batches.back().texture == texture;
			if (isSameAsLast) {
				batches.back().vertexCount += UI_VERTEX_COUNT_PER_QUAD;
			}
			else {
				batches.push_back(UIBatch{ quad.type, texture, startVertex, UI_VERTEX_COUNT_PER_QUAD });
			}
			startVertex += UI_VERTEX_COUNT_PER_QUAD;
		}
	}
} // namespace fangEngine::render
