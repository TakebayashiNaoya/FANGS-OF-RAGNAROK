/**
 * @file DebugLinePass.h
 * @brief 当たり判定の形などを確かめるための線を描くクラス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Math/Vector.h"

#include "Render/RenderContext.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderView;


	/**
	 * @brief AddLineで積んだ線を、Renderで描いて空にするクラス
	 * Debug/Profileだけで動き、Releaseでは何もしない。
	 */
	class DebugLinePass : private core::Noncopyable
	{
	public:
		static constexpr UINT	MAX_LINE_COUNT	= 16384;	// 超えた分は描かない


	public:
		explicit DebugLinePass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Debug)
			, m_pixelShader(memory, core::enMemoryCategory_Debug)
			, m_pendingVertices(memory, core::enMemoryCategory_Debug, "DebugLinePass")
		{}

		void Initialize(RenderContext& renderContext);

		void AddLine(const core::Vector3& start, const core::Vector3& end, const core::Vector3& color);

		/**
		 * @brief 積んだ線をシーンの絵に重ね、次のフレームのために空にする
		 * 受け取る物：カメラ。線はAddLineで積んだ物を使う
		 * 描き先：sceneTarget
		 * 描き方：深度と比べず、物の中にある線も見えるように描く
		 */
		void Render(RenderContext& renderContext, const RenderView& renderView);


	private:
		struct LineVertex
		{
			core::Vector3	position{};
			core::Vector3	color{};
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
		core::Vector<LineVertex>	m_pendingVertices;
	};
} // namespace fangEngine::render
