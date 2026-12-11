/**
 * @file ModelRender.h
 * @brief GameObjectがモデルを描くための部品
 */
#pragma once
#include <span>
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "RenderScene.h"


namespace fangEngine::render
{
	/**
	 * @brief GameObjectがモデルを描くための部品
	 * @details RenderSceneのCreateModelRenderで作る。
	 */
	class ModelRender : public core::MemoryObject, private core::Noncopyable
	{
	public:
		~ModelRender();

		void SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale = core::Vector3::ONE);

		/** @brief 骨の行列を書き換える。骨のないモデルで呼ぶと止まる */
		void SetBoneMatrices(std::span<const core::Matrix> matrices);


	private:
		ModelRender(RenderScene& renderScene, ProxyId proxyId) : m_renderScene(renderScene), m_proxyId(proxyId) {}


	private:
		RenderScene& m_renderScene;
		ProxyId      m_proxyId;

		friend class RenderScene; // 枠を取ってから作るため
	};
} // namespace fangEngine::render
