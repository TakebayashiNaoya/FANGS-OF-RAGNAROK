/**
 * @file SceneLight.h
 * @brief シーンのライトをまとめた構造体
 */
#pragma once
#include "Core/Math/Vector.h"


namespace fangEngine::render
{
	// 点光源の数の上限。Lighting.hlsliのMAX_POINT_LIGHT_COUNTと同じにする
	constexpr int MAX_POINT_LIGHT_COUNT = 16;


	/**
	 * @brief ディレクションライトの情報をまとめた構造体
	 */
	struct DirectionLight
	{
		core::Vector3 direction; // 光が進む向き（単位ベクトル）
		core::Vector3 color;     // 光の色
	};


	/**
	 * @brief ポイントライトの情報をまとめた構造体
	 */
	struct PointLight
	{
		core::Vector3 position; // ワールドの位置
		float         range;    // 光が届く距離
		core::Vector3 color;    // 光の色（強さを含む）
	};


	/**
	 * @brief シーンのライトをまとめた構造体
	 */
	struct SceneLight
	{
		DirectionLight directionLight;                     // ディレクションライト
		core::Vector3  ambientColor;                       // アンビエントライトの色
		PointLight     pointLights[MAX_POINT_LIGHT_COUNT]; // ポイントライト
		int            pointLightCount = 0;                // 使うポイントライトの数
		// TODO：スポットライトは後で追加する
	};
} // namespace fangEngine::render
