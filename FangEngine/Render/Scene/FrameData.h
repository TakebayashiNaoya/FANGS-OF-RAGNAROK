/**
 * @file FrameData.h
 * @brief パスの間で受け渡す物と、ゲーム側から来る物をまとめた構造体
 */
#pragma once
#include <d3d12.h>

#include "GBufferTarget.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderScene;
	class RenderView;
	class UIDrawList;
	struct SceneLight;


	/**
	 * @brief パスの間で受け渡す物と、ゲーム側から来る物をまとめた構造体
	 * 書くのはRenderingEngineだけで、パスは読むだけ。
	 */
	struct FrameData
	{
		// Initializeで1回だけ置く物
		D3D12_GPU_DESCRIPTOR_HANDLE	shadowMapSRV{};
		D3D12_GPU_DESCRIPTOR_HANDLE	gBufferSRVs[enGBufferSurface_Num]{};
		D3D12_GPU_DESCRIPTOR_HANDLE	depthSRV{};

		// 毎フレームExecuteの頭で置く物
		D3D12_GPU_VIRTUAL_ADDRESS	lightConstantBufferAddress	= 0;
		const RenderScene*	renderScene	= nullptr;
		const RenderView*	renderView	= nullptr;
		const SceneLight*	sceneLight	= nullptr;
		const UIDrawList*	uiDrawList	= nullptr;
	};
} // namespace fangEngine::render
