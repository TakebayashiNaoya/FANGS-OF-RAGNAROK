/**
 * @file FrameTargetFormats.h
 * @brief 描き先の形式の定数
 */
#pragma once
#include <dxgi.h>


namespace fangEngine::render
{
	// 描き先を作るRenderingEngineと、パイプラインステートを作るパスが、同じ値を読む。
	// シャドウマップの形式はShadowSettings.hに、Gバッファの形式はGBufferTarget.cppにある。
	constexpr DXGI_FORMAT DEPTH_BUFFER_TARGET_FORMAT	= DXGI_FORMAT_D32_FLOAT;
	constexpr DXGI_FORMAT SCENE_TARGET_FORMAT			= DXGI_FORMAT_R8G8B8A8_UNORM;
} // namespace fangEngine::render
