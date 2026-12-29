/**
 * @file GpuResource.h
 * @brief GPUのリソースと、その量を足したカウンタを持つクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief GPUのリソースと、その量を足したカウンタを持つクラス
	 * RenderContext::CreateResourceで作ったときに足し、壊すときに同じ量を引く。
	 */
	class GpuResource : private core::Noncopyable
	{
	public:
		GpuResource() = default;
		~GpuResource();

		GpuResource(GpuResource&& other) noexcept;
		GpuResource& operator=(GpuResource&& other) noexcept;

		inline ID3D12Resource* Get() const { return m_resource.Get(); }


	private:
		friend class RenderContext;

		GpuResource(Microsoft::WRL::ComPtr<ID3D12Resource> resource, core::MemoryCounter& counter, core::EnMemoryCategory category);

		/** @brief 足した量を引いて、リソースを手放す */
		void Release();


	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> m_resource;
		core::MemoryCounter*                   m_counter  = nullptr;
		core::EnMemoryCategory                 m_category = core::enMemoryCategory_Other;
		size_t                                 m_size     = 0;
	};
} // namespace fangEngine::render
