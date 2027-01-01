/**
 * @file ModelDrawer.h
 * @brief モデルを描くパスが共有する、物ごとの定数バッファと描く処理を持つクラス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Buffer/ConstantBuffer.h"

#include "RenderPath.h"
#include "RenderScene.h"
#include "RenderView.h"


namespace fangEngine::resource
{
	struct Mesh;
}


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief モデルを描くパスが共有する、物ごとの定数バッファと描く処理を持つクラス
	 * 描き先は切り替えず、ルートシグネチャとパイプラインステートは使うパスが持つ。
	 */
	class ModelDrawer : private core::Noncopyable
	{
	public:
		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_ObjectConstants,          // b0：物ごとの行列（頂点シェーダー）
			enRootParameter_MaterialConstants,        // b1：マテリアルの値（ピクセルシェーダー）
			enRootParameter_LightConstants,           // b2：シーンのライト（ピクセルシェーダー）
			enRootParameter_BaseColorTexture,         // t0：ベースカラーのテクスチャ
			enRootParameter_AlphaTexture,             // t1：透明度のテクスチャ
			enRootParameter_NormalTexture,            // t2：法線のテクスチャ
			enRootParameter_BoneMatrices,             // b3：骨の行列（頂点シェーダー）
			enRootParameter_MetallicRoughnessTexture, // t3：metallicRoughnessのテクスチャ
			enRootParameter_Num
		};

		// 不透明のメッシュを描くパイプラインステートの組
		struct OpaquePipelineStates
		{
			PipelineState standard;           // 骨のないモデル
			PipelineState doubleSided;        // 骨のないモデルのMASKのメッシュ（毛など）
			PipelineState skinned;            // 骨のあるモデル
			PipelineState skinnedDoubleSided; // 骨のあるモデルのMASKのメッシュ
		};


	public:
		void Initialize(RenderContext& renderContext);

		/** @brief 物ごとの行列と骨の行列を定数バッファに書く */
		void UpdateConstants(UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView);


		//=====================================//
		// パスのRenderが使う関数群
		//=====================================//
		/** @brief 描き方が合うメッシュだけを、組から選んだパイプラインステートで描く */
		void RenderOpaqueMeshes(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, RenderPath renderPath, const OpaquePipelineStates& pipelineStates) const;
		/** @brief 物の行列と骨の行列の場所をセットする */
		void BindObject(ID3D12GraphicsCommandList* commandList, UINT frameIndex, RenderObjectId renderObjectId, const RenderObject& renderObject) const;
		/** @brief メッシュ1つ分のマテリアルとテクスチャをセットして描く */
		void DrawMesh(ID3D12GraphicsCommandList* commandList, const RenderObject& renderObject, const resource::Mesh& mesh, ID3D12PipelineState* pipelineState) const;

		// 影のパスが同じ行列を読むため、場所を渡す
		inline D3D12_GPU_VIRTUAL_ADDRESS GetObjectConstantBufferAddress(UINT frameIndex, RenderObjectId renderObjectId) const { return m_constantBuffer.GetGpuVirtualAddress(frameIndex, renderObjectId); }
		inline D3D12_GPU_VIRTUAL_ADDRESS GetBoneMatricesConstantBufferAddress(UINT frameIndex, BoneMatricesId boneMatricesId) const { return m_boneMatricesConstantBuffer.GetGpuVirtualAddress(frameIndex, boneMatricesId); }


		//=====================================//
		// パスのInitializeが使う関数群
		//=====================================//
		/** @brief シェーダーに渡す値の場所を決めるルートシグネチャを作る */
		static void CreateRootSignature(ID3D12Device* device, RootSignature& rootSignature);
		/** @brief 頂点シェーダーと裏面の描き方を替えて、不透明の組を作る */
		static void CreateOpaquePipelineStates(ID3D12Device* device, D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc, const Shader& vertexShader, const Shader& skinnedVertexShader, OpaquePipelineStates& pipelineStates);
		/** @brief 骨のないモデルの頂点の読み方 */
		static D3D12_INPUT_LAYOUT_DESC GetInputLayout();
		/** @brief 骨のあるモデルの頂点の読み方 */
		static D3D12_INPUT_LAYOUT_DESC GetSkinnedInputLayout();


	private:
		// 物ごとの行列をまとめた構造体(b0)
		struct ObjectConstants
		{
			core::Matrix worldViewProjection; // ワールド行列とビュー行列とプロジェクション行列の積
			core::Matrix world;               // ワールド行列
		};


	private:
		ConstantBuffer<ObjectConstants> m_constantBuffer;             // 毎フレームの物ごとの行列をGPUへ渡す定数バッファ。RenderSceneの枠と同じ数だけ並べる
		ConstantBuffer<BoneMatrices>    m_boneMatricesConstantBuffer; // 毎フレームの骨の行列をGPUへ渡す定数バッファ。RenderSceneの骨の枠と同じ数だけ並べる
	};
} // namespace fangEngine::render
