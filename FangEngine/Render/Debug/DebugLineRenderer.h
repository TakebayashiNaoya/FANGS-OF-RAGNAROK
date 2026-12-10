/**
 * @file DebugLineRenderer.h
 * @brief 当たり判定の形などを確かめるための線を描くクラス
 */
#pragma once
#include <d3d12.h>
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/StlAllocator.h"
#include "Render/Device/RenderContext.h"
#include "Render/Device/RootSignature.h"
#include "Render/Device/PipelineState.h"
#include "Render/Device/Shader.h"


namespace fangEngine::render
{
	/**
	 * @brief AddLineで積んだ線を、Renderで描いて空にするクラス
	 * Debug/Profileだけで動き、Releaseでは何もしない。
	 */
	class DebugLineRenderer : private core::Noncopyable
	{
	public:
		static constexpr UINT MAX_LINE_COUNT = 16384; // 超えた分は描かない


	public:
		explicit DebugLineRenderer(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Debug)
			, m_pixelShader(memory, core::enMemoryCategory_Debug)
			, m_pendingVertices(memory, core::enMemoryCategory_Debug, "DebugLineRenderer")
		{}
		bool Initialize(RenderContext& renderContext);

		void AddLine(const core::Vector3& start, const core::Vector3& end, const core::Vector3& color);

		/** @brief 積んだ線を奥行きで隠さずに描き、次のフレームのために空にする */
		void Render(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const core::Matrix& viewProjection);


	private:
		struct LineVertex
		{
			core::Vector3 position{};
			core::Vector3 color{};
		};


	private:
		Shader			m_vertexShader;
		Shader			m_pixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_pipelineState;

		// GPUが前のフレームの線を読んでいる間に書き換えないよう、フレームの数だけ持つ
		GpuResource	m_vertexBuffers[RenderContext::RENDER_TARGET_COUNT];
		LineVertex*	m_mappedVertices[RenderContext::RENDER_TARGET_COUNT]{};

		// AddLineはBeginFrameの前に呼ばれ、書いてよいバッファがまだ決まらないため、いったんここへ積む
		core::Vector<LineVertex> m_pendingVertices;
	};
} // namespace fangEngine::render
