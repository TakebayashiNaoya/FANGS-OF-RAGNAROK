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
#include "RenderScene.h"
#include "SceneLight.h"


namespace fangEngine::render
{
	/**
	 * @brief モデルを描くパス
	 * @details シェーダー、ルートシグネチャ、パイプラインステート、定数バッファを持ち、モデルを描く。
	 */
	class ModelPass
	{
	public:
		/**
		 * @brief モデルを描くパスを作る
		 * @param device GPUのオブジェクトを作るためのID3D12Device
		 * @return 作成に成功したらtrue、失敗したらfalse
		 */
		bool Initialize(ID3D12Device* device);

		/**
		 * @brief RenderSceneに登録されたモデルを全部描く
		 * @param commandList 描画の命令を積むコマンドリスト
		 * @param shaderResourceViewDescriptorHeap モデルのテクスチャのSRVを持つディスクリプタヒープ
		 * @param frameIndex 書き込む定数バッファを決めるフレームの番号
		 * @param renderScene 描く物の一覧
		 * @param viewProjection カメラの見え方を決めるビュー行列とプロジェクション行列の積
		 * @param sceneLight シーンの光
		 */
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
	};
} // namespace fangEngine::render
