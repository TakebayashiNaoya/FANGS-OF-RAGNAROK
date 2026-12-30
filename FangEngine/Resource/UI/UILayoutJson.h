/**
 * @file UILayoutJson.h
 * @brief .layout.jsonと同じ形の構造体と、それを読む関数
 */
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Core/Math/Vector.h"


namespace fangEngine::resource
{
	/**
	 * @brief 親のRectに対する置き方。ui::UITransformと同じ中身
	 * @details 数字は基準の高さ1080でのピクセル。
	 */
	struct UILayoutTransform
	{
		core::Vector2 anchorMin;
		core::Vector2 anchorMax;
		core::Vector2 pivot;
		core::Vector2 position;
		core::Vector2 size;
	};


	/** @brief オブジェクトの置き方の既定。親の真ん中の点 */
	constexpr UILayoutTransform DEFAULT_OBJECT_TRANSFORM{ { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.5f, 0.5f }, {}, {} };

	/** @brief パーツの置き方の既定。持ち主のRectいっぱい */
	constexpr UILayoutTransform DEFAULT_PARTS_TRANSFORM{ { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 0.5f, 0.5f }, {}, {} };


	/**
	 * @brief .layout.jsonの中身。パスは.layout.jsonのフォルダからの相対パス
	 * @details nlohmann/jsonが読む間は標準の確保を使うため、この構造体も標準のコンテナで持つ。
	 */
	struct UILayoutJson
	{
		// "type": "Image"。UIImageになる
		struct Image
		{
			UILayoutTransform	transform = DEFAULT_PARTS_TRANSFORM;
			core::Vector4		color = core::Vector4::ONE;	// sRGBの値
			std::string			texture;					// 空なら色だけで塗る
		};
		// "type": "Gauge"。UIGaugeになる
		struct Gauge
		{
			UILayoutTransform	transform = DEFAULT_PARTS_TRANSFORM;
			core::Vector4		backgroundColor;
			core::Vector4		fillColor;
		};
		using Parts = std::variant<Image, Gauge>;

		struct Object
		{
			std::string				name;
			UILayoutTransform		transform = DEFAULT_OBJECT_TRANSFORM;
			std::vector<Parts>		parts;		// 描く順
			std::vector<Object>		children;	// 描く順
		};

		std::vector<Object>	objects;	// 画面の直下に足す。描く順
	};


	/** @brief .layout.jsonの中身を読む。形が違えば空を返す */
	std::optional<UILayoutJson> ParseUILayoutJson(std::string_view text);
} // namespace fangEngine::resource
