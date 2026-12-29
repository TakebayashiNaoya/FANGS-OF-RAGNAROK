/**
 * @file GpuResource.cpp
 * @brief GPUのリソースと、その量を足したカウンタを持つクラスの実装
 */
#include "GpuResource.h"

#include <utility>

#include "GpuMemory.h"


namespace fangEngine::render
{
	GpuResource::GpuResource(Microsoft::WRL::ComPtr<ID3D12Resource> resource, core::MemoryCounter& counter, core::EnMemoryCategory category)
		: m_resource(std::move(resource))
		, m_counter(&counter)
		, m_category(category)
		, m_size(QueryGpuMemorySize(m_resource.Get()))
	{
		m_counter->Add(m_category, m_size);
	}


	GpuResource::~GpuResource()
	{
		Release();
	}


	GpuResource::GpuResource(GpuResource&& other) noexcept
		: m_resource(std::move(other.m_resource))
		, m_counter(std::exchange(other.m_counter, nullptr))
		, m_category(other.m_category)
		, m_size(std::exchange(other.m_size, 0))
	{
	}


	GpuResource& GpuResource::operator=(GpuResource&& other) noexcept
	{
		if (this == &other) return *this;

		Release();
		m_resource = std::move(other.m_resource);
		m_counter  = std::exchange(other.m_counter, nullptr);
		m_category = other.m_category;
		m_size     = std::exchange(other.m_size, 0);
		return *this;
	}


	void GpuResource::Release()
	{
		if (m_counter != nullptr) {
			m_counter->Subtract(m_category, m_size);
		}
		m_resource.Reset();
		m_counter = nullptr;
		m_size    = 0;
	}
} // namespace fangEngine::render
