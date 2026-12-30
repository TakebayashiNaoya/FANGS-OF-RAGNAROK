/**
 * @file RenderScene.cpp
 * @brief 描く物の一覧の実装
 */
#include "RenderScene.h"

#include <algorithm>

#include "Core/Log.h"

#include "Resource/Model/Model.h"
#include "ModelRender.h"


namespace fangEngine::render
{
	std::unique_ptr<ModelRender> RenderScene::CreateModelRender(const ModelInitData& initData)
	{
		const RenderObjectId renderObjectId = AddRenderObject(*initData.model, core::Matrix{});
		if (renderObjectId == INVALID_RENDER_OBJECT_ID) return nullptr;

		auto modelRender = std::unique_ptr<ModelRender>(new (m_memory, core::enMemoryCategory_Render, "ModelRender") ModelRender(*this, renderObjectId));
		modelRender->SetForwardRendering(initData.isForwardRendering);
		modelRender->SetVisible(initData.isVisible);
		modelRender->SetPbrOffset(initData.metallicOffset, initData.roughnessOffset);
		return modelRender;
	}


	RenderObjectId RenderScene::AddRenderObject(const resource::Model& model, const core::Matrix& world)
	{
		// 描く物の枠を取る。足りなければここで断る
		const RenderObjectId renderObjectId = m_renderObjects.Add(RenderObject{ &model, world, INVALID_BONE_MATRICES_ID });
		if (renderObjectId == INVALID_RENDER_OBJECT_ID) {
			core::LogError(L"RenderSceneの枠が足りません。");
			return INVALID_RENDER_OBJECT_ID;
		}

		// 骨のないモデルは、骨の行列の枠を取らずに返す
		if (model.GetBones().empty()) return renderObjectId;

		// 骨の行列の枠を足す
		// 骨の枠が足りないときは、先に取った描く物の枠を返して断る
		const BoneMatricesId boneMatricesId = m_boneMatrices.Add(BoneMatrices{});
		if (boneMatricesId == INVALID_BONE_MATRICES_ID) {
			core::LogError(L"RenderSceneの骨の行列の枠が足りません。");
			m_renderObjects.Remove(renderObjectId);
			return INVALID_RENDER_OBJECT_ID;
		}
		m_renderObjects[renderObjectId].boneMatricesId = boneMatricesId;

		return renderObjectId;
	}



	void RenderScene::RemoveRenderObject(RenderObjectId renderObjectId)
	{
		// 骨の枠は一覧の枠が覚えているため、一覧の枠を空ける前に返す
		const BoneMatricesId boneMatricesId = m_renderObjects[renderObjectId].boneMatricesId;
		if (boneMatricesId != INVALID_BONE_MATRICES_ID) m_boneMatrices.Remove(boneMatricesId);
		m_renderObjects.Remove(renderObjectId);
	}


	void RenderScene::UpdateTransform(RenderObjectId renderObjectId, const core::Matrix& world)
	{
		m_renderObjects[renderObjectId].world = world;
	}


	void RenderScene::UpdateBoneMatrices(RenderObjectId renderObjectId, std::span<const core::Matrix> matrices)
	{
		// 骨のないモデルに書こうとしたら、呼ぶ側の間違いのため止める
		const BoneMatricesId boneMatricesId = m_renderObjects[renderObjectId].boneMatricesId;
		if (boneMatricesId == INVALID_BONE_MATRICES_ID) {
			core::Fatal(L"骨のないモデルに骨の行列を書こうとしました。");
		}
		if (matrices.size() > resource::MAX_BONE_COUNT) {
			core::Fatal(L"骨の行列の数が上限を超えています。");
		}
		// 渡された数だけ写す。残りの骨は前の値のまま
		std::ranges::copy(matrices, m_boneMatrices[boneMatricesId].bones);
	}


	void RenderScene::UpdateForwardRendering(RenderObjectId renderObjectId, bool isForwardRendering)
	{
		m_renderObjects[renderObjectId].isForwardRendering = isForwardRendering;
	}


	void RenderScene::UpdateVisible(RenderObjectId renderObjectId, bool isVisible)
	{
		m_renderObjects[renderObjectId].isVisible = isVisible;
	}


	void RenderScene::UpdatePbrOffset(RenderObjectId renderObjectId, float metallicOffset, float roughnessOffset)
	{
		m_renderObjects[renderObjectId].metallicOffset  = metallicOffset;
		m_renderObjects[renderObjectId].roughnessOffset = roughnessOffset;
	}
} // namespace fangEngine::render
