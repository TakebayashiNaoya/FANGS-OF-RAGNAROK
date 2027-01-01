/**
 * @file FrameTargets.h
 * @brief 1フレームの描き先を、使う順にまとめた構造体
 */
#pragma once
#include <array>
#include <dxgi.h>

#include "Render/BackBufferTarget.h"
#include "Render/DepthTarget.h"
#include "Render/RenderTarget.h"

#include "GBufferTarget.h"


namespace fangEngine::render
{
	/**
	 * @brief 1フレームの描き先を、使う順にまとめた構造体
	 * 持つのはRenderingEngineで、描き先の切り替えもRenderingEngineがする。
	 */
	struct FrameTargets
	{
		// パイプラインステートを作る側が読む、形式と消す色
		static constexpr DXGI_FORMAT          DEPTH_BUFFER_TARGET_FORMAT = DXGI_FORMAT_D32_FLOAT;
		static constexpr DXGI_FORMAT          SCENE_TARGET_FORMAT        = DXGI_FORMAT_R8G8B8A8_UNORM;
		static constexpr std::array<float, 4> SCENE_TARGET_CLEAR_COLOR   = { 0.5f, 0.5f, 0.5f, 1.0f };

		DepthTarget       shadowMapTarget;        // 太陽から見た深度
		DepthTarget       depthBufferTarget;      // カメラから見た深度
		GBufferTarget     gBufferTarget;          // モデルの素材
		RenderTarget      sceneTarget;            // ライティングの結果。フォワードと線を重ねる
		BackBufferTarget* outputTarget = nullptr; // 画面に出す絵。今のバックバッファを、Executeの頭で借りる
	};
} // namespace fangEngine::render
