/**
 * @file RootSignature.h
 * @brief ルートシグネチャを管理するクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	/**
	 * @brief ルートシグネチャを管理するクラス
	 */
	class RootSignature : private core::Noncopyable
	{
	public:
		void Initialize(ID3D12Device* device, const D3D12_ROOT_SIGNATURE_DESC& rootSignatureDesc);

		inline ID3D12RootSignature* GetRootSignature() const { return m_rootSignature.Get(); }


	private:
		Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
	};
} // namespace fangEngine::render
