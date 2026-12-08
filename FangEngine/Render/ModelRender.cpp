/**
 * @file ModelRender.cpp
 * @brief GameObjectがモデルを描くための部品の実装
 */
#include "ModelRender.h"
#include "Resource/ResourceManager.h"


namespace fangEngine::render
{
	ModelRender::~ModelRender()
	{
		RenderScene::GetInstance().RemoveProxy(m_proxyId);
	}


	bool ModelRender::Initialize(const std::filesystem::path& filePath)
	{
		m_model = resource::ResourceManager::GetInstance().LoadModel(filePath);
		return m_model != nullptr;
	}


	void ModelRender::Start()
	{
		if (m_model == nullptr) return;
		m_proxyId = RenderScene::GetInstance().AddProxy(*m_model, m_world);
	}


	void ModelRender::SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale)
	{
		m_world = core::Matrix::Scaling(scale) * core::Matrix::Rotation(rotation) * core::Matrix::Translation(position);
		RenderScene::GetInstance().UpdateTransform(m_proxyId, m_world);
	}
} // namespace fangEngine::render
