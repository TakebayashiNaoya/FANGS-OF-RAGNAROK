/**
 * @file ModelPass.h
 * @brief モデルを描くパス
 */
#pragma once
#include <d3d12.h>
#include "Shader.h"
#include "RootSignature.h"
#include "PipelineState.h"
#include "ConstantBuffer.h"
#include "Core/Math/Matrix.h"
#include "Core/Memory/MemoryCounter.h"
#include "RenderScene.h"
#include "SceneLight.h"


namespace fangEngine::render
{
	/**
	 * @brief モデルを描くパス
	 */
	class ModelPass
	{
	public:
		explicit ModelPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render), m_pixelShader(memory, core::enMemoryCategory_Render) {}
		~ModelPass();
		bool Initialize(ID3D12Device* device, core::MemoryCounter& gpuMemoryCounter);

		/** @brief RenderSceneに登録されたモデルを全部描く */
		void Render(
			ID3D12GraphicsCommandList* commandList,
			ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
			UINT frameIndex,
			const RenderScene& renderScene,
			const core::Matrix& viewProjection,
			const SceneLight& sceneLight
		);


	private:
		Shader         m_vertexShader;             // 頂点の位置を決めるシェーダー
		Shader         m_pixelShader;              // テクスチャの色で塗り、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature  m_rootSignature;            // シェーダーに渡す値の場所を決めるルートシグネチャ
		PipelineState  m_pipelineState;            // シェーダーやルートシグネチャなどをまとめたパイプラインステート
		PipelineState  m_doubleSidedPipelineState; // MASKのメッシュ（毛など）を描くパイプラインステート
		ConstantBuffer m_constantBuffer;           // 毎フレームの物ごとの行列をGPUへ渡す定数バッファ。RenderSceneの枠と同じ数だけ並べる
		ConstantBuffer m_lightConstantBuffer;      // 毎フレームの光の情報をGPUへ渡す定数バッファ

		core::MemoryCounter* m_gpuMemoryCounter = nullptr; // 定数バッファの量を足した先。壊すときに同じ量を引く
	};
} // namespace fangEngine::render
