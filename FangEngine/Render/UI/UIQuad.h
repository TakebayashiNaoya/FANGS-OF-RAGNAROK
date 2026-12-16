/**
 * @file UIQuad.h
 * @brief UIPassが描くUIのQuad1つ
 */
#pragma once
#include "Core/Math/Vector.h"


namespace fangEngine::resource
{
	class Texture;
}


namespace fangEngine::render
{
	/** @brief Quadの塗り方。種類ごとにピクセルシェーダーが違う */
	enum EnUIQuadType
	{
		enUIQuadType_Solid, // 色だけで塗る
		enUIQuadType_Image, // テクスチャに色を掛ける
		enUIQuadType_Text,  // フォントのテクスチャの字の形で塗る
	};


	/**
	 * @brief 描くQuad1つ
	 * @details 座標はバックバッファのピクセルで、原点は左上。
	 * 色はsRGBの値で、アルファは乗算済みにしない。
	 */
	struct UIQuad
	{
		EnUIQuadType             type    = enUIQuadType_Solid;
		core::Vector2            min;                         // 左上の角
		core::Vector2            max;                         // 右下の角
		core::Vector2            uvMin   = core::Vector2::ZERO; // 左上の角に貼るテクスチャの位置
		core::Vector2            uvMax   = core::Vector2::ONE;  // 右下の角に貼るテクスチャの位置
		core::Vector4            color   = core::Vector4::ONE;
		const resource::Texture* texture = nullptr;             // Solidのときは使わない
	};
} // namespace fangEngine::render
