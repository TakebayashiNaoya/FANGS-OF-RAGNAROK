/**
 * @file ModelRender.cpp
 * @brief GameObjectがモデルを描くための部品の実装
 */
#include "ModelRender.h"


namespace fangEngine::render
{
	ModelRender::~ModelRender()
	{
		m_renderScene.RemoveProxy(m_proxyId);
	}


	void ModelRender::SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale)
	{
		const core::Matrix world = core::Matrix::Scaling(scale) * core::Matrix::Rotation(rotation) * core::Matrix::Translation(position);
		m_renderScene.UpdateTransform(m_proxyId, world);
	}


	void ModelRender::SetBoneMatrices(std::span<const core::Matrix> matrices)
	{
		m_renderScene.UpdateBoneMatrices(m_proxyId, matrices);
	}
} // namespace fangEngine::render
