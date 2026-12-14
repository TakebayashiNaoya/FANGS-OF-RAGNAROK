/**
 * @file ModelRender.cpp
 * @brief GameObjectがモデルを描くための部品の実装
 */
#include "ModelRender.h"


namespace fangEngine::render
{
	ModelRender::~ModelRender()
	{
		m_renderScene.RemoveRenderObject(m_renderObjectId);
	}


	void ModelRender::SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale)
	{
		const core::Matrix world = core::Matrix::Scaling(scale) * core::Matrix::Rotation(rotation) * core::Matrix::Translation(position);
		m_renderScene.UpdateTransform(m_renderObjectId, world);
	}


	void ModelRender::SetBoneMatrices(std::span<const core::Matrix> matrices)
	{
		m_renderScene.UpdateBoneMatrices(m_renderObjectId, matrices);
	}


	const core::Matrix& ModelRender::GetWorld() const
	{
		return m_renderScene.GetRenderObjects()[m_renderObjectId].world;
	}
} // namespace fangEngine::render
