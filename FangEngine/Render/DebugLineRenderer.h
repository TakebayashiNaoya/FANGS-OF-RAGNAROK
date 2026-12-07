/**
 * @file DebugLineRenderer.h
 * @brief 当たりの形などを確かめるための線を描くクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <vector>
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "Core/Math/Vector.h"
#include "RenderContext.h"
#include "RootSignature.h"
#include "PipelineState.h"
#include "Shader.h"


namespace fangEngine::render
{
	/**
	 * @brief 当たりの形などを確かめるための線を描くクラス
	 * @details AddLineで積んだ線を、Renderで描いて空にする。
	 * Debug/Profileだけで動き、Releaseでは何もしない。
	 * 積める本数は決まっていて、超えた分は描かない。
	 */
	class DebugLineRenderer : private core::Noncopyable
	{
	public:
		static constexpr UINT MAX_LINE_COUNT = 16384;


	public:
		bool Initialize(ID3D12Device* device);

		void AddLine(const core::Vector3& start, const core::Vector3& end, const core::Vector3& color);

		/**
		 * @brief 積んだ線を描き、次のフレームのために空にする
		 * @details 奥行きで隠さないため、モデルの中のカプセルも見える。
		 */
		void Render(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const core::Matrix& viewProjection);


	private:
		struct LineVertex
		{
			core::Vector3 position{};
			core::Vector3 color{};
		};


	private:
		Shader        m_vertexShader;
		Shader        m_pixelShader;
		RootSignature m_rootSignature;
		PipelineState m_pipelineState;

		// GPUが前のフレームの線を読んでいる間に書き換えないよう、フレームの数だけ持つ
		Microsoft::WRL::ComPtr<ID3D12Resource> m_vertexBuffers[RenderContext::RENDER_TARGET_COUNT];
		LineVertex*                            m_mappedVertices[RenderContext::RENDER_TARGET_COUNT]{};

		// AddLineはBeginFrameの前に呼ばれ、書いてよいバッファがまだ決まらないため、いったんここへ積む
		std::vector<LineVertex> m_pendingVertices;
	};
} // namespace fangEngine::render
