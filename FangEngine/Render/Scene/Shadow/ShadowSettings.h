/**
 * @file ShadowSettings.h
 * @brief 影の設定。定数は作り直しが要る物、構造体は窓で毎フレーム替えられる物
 */
#pragma once
#include <cstdint>
#include <dxgiformat.h>


namespace fangEngine::render
{
	// リソースかPSOに焼き込むため、書き換えてビルドし直して比べる。
	constexpr std::uint32_t	MAX_SHADOW_CASCADE_COUNT	= 4;
	constexpr std::uint32_t	SHADOW_CASCADE_COUNT		= 3;
	constexpr std::uint32_t	SHADOW_MAP_SIZE				= 2048;
	constexpr DXGI_FORMAT	SHADOW_MAP_FORMAT			= DXGI_FORMAT_D32_FLOAT;
	constexpr float			SLOPE_SCALED_DEPTH_BIAS		= 2.0f;

	static_assert(SHADOW_CASCADE_COUNT >= 1 && SHADOW_CASCADE_COUNT <= MAX_SHADOW_CASCADE_COUNT);
	static_assert(SHADOW_MAP_FORMAT == DXGI_FORMAT_D32_FLOAT || SHADOW_MAP_FORMAT == DXGI_FORMAT_D16_UNORM);


	/** @brief PCFで読む幅 */
	enum class ShadowFilter : std::uint32_t
	{
		None,
		Pcf3x3,
		Pcf5x5,
	};


	/**
	 * @brief 窓で替える影の設定
	 */
	struct ShadowSettings
	{
		bool			isEnabled				= true;
		float			logarithmicSplitRatio	= 0.5f;		// 0で等間隔、1で対数
		ShadowFilter	filter					= ShadowFilter::Pcf3x3;
		float			blendBandRatio			= 0.1f;		// つなぎ目の帯の幅。球の半径に対する割合
		float			normalOffsetTexels		= 1.0f;		// 法線の向きへずらす量。テクセルの数
		float			lightOffsetTexels		= 0.05f;	// ライトの向きへずらす量。テクセルの数
		float			shadowDistance			= 50.0f;	// 影の距離（m）
		bool			isCascadeColorVisible	= false;
	};
} // namespace fangEngine::render
