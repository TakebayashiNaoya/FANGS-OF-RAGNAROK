/**
 * @file RenderScene.cpp
 * @brief 描く物の一覧の実装
 */
#include "RenderScene.h"
#include "Core/Log.h"
#include "ModelRender.h"


namespace fangEngine::render
{
	std::unique_ptr<ModelRender> RenderScene::CreateModelRender(const Model& model, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale)
	{
		const ProxyId proxyId = AddProxy(model, core::Matrix{});
		if (proxyId == INVALID_PROXY_ID) return nullptr;

		auto modelRender = std::unique_ptr<ModelRender>(new (m_memory, core::enMemoryCategory_Render, "ModelRender") ModelRender(*this, proxyId));
		modelRender->SetTransform(position, rotation, scale);
		return modelRender;
	}


	ProxyId RenderScene::AddProxy(const Model& model, const core::Matrix& world)
	{
		for (ProxyId proxyId = 0; proxyId < MAX_PROXY_COUNT; ++proxyId)
		{
			ModelProxy& proxy = m_proxies[proxyId];
			if (proxy.model != nullptr) continue;

			proxy.model = &model;
			proxy.world = world;
			return proxyId;
		}

		core::LogError(L"RenderSceneの枠が足りません。");
		return INVALID_PROXY_ID;
	}


	void RenderScene::RemoveProxy(ProxyId proxyId)
	{
		if (proxyId >= MAX_PROXY_COUNT) return;
		m_proxies[proxyId] = ModelProxy{};
	}


	void RenderScene::UpdateTransform(ProxyId proxyId, const core::Matrix& world)
	{
		if (proxyId >= MAX_PROXY_COUNT) return;
		m_proxies[proxyId].world = world;
	}
} // namespace fangEngine::render
