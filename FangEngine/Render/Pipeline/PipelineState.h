/**
 * @file PipelineState.h
 * @brief パイプラインステートを管理するクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	/**
	 * @brief パイプラインステートを管理するクラス
	 */
	class PipelineState : private core::Noncopyable
	{
	public:
		void Initialize(ID3D12Device* device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& pipelineStateDesc);

		inline ID3D12PipelineState* GetPipelineState() const { return m_pipelineState.Get(); }


	private:
		Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;
	};
} // namespace fangEngine::render
