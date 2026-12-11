/**
 * @file RenderScene.cpp
 * @brief 描く物の一覧の実装
 */
#include "RenderScene.h"
#include <algorithm>
#include "Core/Log.h"
#include "Render/Model/Model.h"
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
		// 骨のあるモデルだけ、骨の行列の枠を先に取る
		// 骨の枠が足りないときは、一覧の枠を取る前に断る
		BoneMatricesId boneMatricesId = INVALID_BONE_MATRICES_ID;
		if (model.GetBones().empty() == false) {
			boneMatricesId = m_boneMatrices.Add(BoneMatrices{});
			if (boneMatricesId == INVALID_BONE_MATRICES_ID) {
				core::LogError(L"RenderSceneの骨の行列の枠が足りません。");
				return INVALID_PROXY_ID;
			}
		}

		// 一覧の枠を取る
		// 一覧の枠が足りないときは、先に取った骨の枠を返す
		const ProxyId proxyId = m_proxies.Add(ModelProxy{ &model, world, boneMatricesId });
		if (proxyId == INVALID_PROXY_ID) {
			core::LogError(L"RenderSceneの枠が足りません。");
			if (boneMatricesId != INVALID_BONE_MATRICES_ID) m_boneMatrices.Remove(boneMatricesId);
		}
		return proxyId;
	}


	void RenderScene::RemoveProxy(ProxyId proxyId)
	{
		// 骨の枠は一覧の枠が覚えているため、一覧の枠を空ける前に返す
		const BoneMatricesId boneMatricesId = m_proxies[proxyId].boneMatricesId;
		if (boneMatricesId != INVALID_BONE_MATRICES_ID) m_boneMatrices.Remove(boneMatricesId);
		m_proxies.Remove(proxyId);
	}


	void RenderScene::UpdateTransform(ProxyId proxyId, const core::Matrix& world)
	{
		m_proxies[proxyId].world = world;
	}


	void RenderScene::UpdateBoneMatrices(ProxyId proxyId, std::span<const core::Matrix> matrices)
	{
		// 骨のないモデルに書こうとしたら、呼ぶ側の間違いのため止める
		const BoneMatricesId boneMatricesId = m_proxies[proxyId].boneMatricesId;
		if (boneMatricesId == INVALID_BONE_MATRICES_ID) {
			core::Fatal(L"骨のないモデルに骨の行列を書こうとしました。");
		}
		if (matrices.size() > MAX_BONE_COUNT) {
			core::Fatal(L"骨の行列の数が上限を超えています。");
		}
		// 渡された数だけ写す。残りの骨は前の値のまま
		std::ranges::copy(matrices, m_boneMatrices[boneMatricesId].bones);
	}
} // namespace fangEngine::render
