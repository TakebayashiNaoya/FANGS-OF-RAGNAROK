/**
 * @file ResourceManager.cpp
 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラスの実装
 */
#include "ResourceManager.h"
#include "Core/Log.h"
#include "Render/Model.h"
#include "Render/ModelData.h"
#include "Render/RenderContext.h"


namespace fangEngine::resource
{
	// unique_ptr<Model>を壊すにはModelの定義が要るため、ここで作って壊す
	ResourceManager& ResourceManager::GetInstance()
	{
		static ResourceManager instance;
		return instance;
	}


	ResourceManager::~ResourceManager() = default;


	void ResourceManager::Finalize()
	{
		m_models.clear();
		m_renderContext = nullptr;
	}


	const render::Model* ResourceManager::LoadModel(const std::filesystem::path& path)
	{
		// すでに持っていたら返す
		const auto found = m_models.find(path.native());
		if (found != m_models.end()) {
			return found->second.get();
		}

		if (m_renderContext == nullptr) {
			core::LogError(L"ResourceManagerが初期化されていません。");
			return nullptr;
		}

		render::ModelData modelData{};
		if (render::LoadModel(path, modelData) == false) return nullptr;

		// テクスチャのコピーを1回でGPUに流す
		// Texture::Initializeはコピーを積むだけで、EndUploadが流して待つまで中身が入らないため。
		auto model = std::make_unique<render::Model>();
		if (m_renderContext->BeginUpload() == false)                 return nullptr;
		if (model->Initialize(*m_renderContext, modelData) == false) return nullptr;
		if (m_renderContext->EndUpload() == false)                   return nullptr;

		const render::Model* loadedModel = model.get();
		m_models.emplace(path.native(), std::move(model));
		return loadedModel;
	}
} // namespace fangEngine::resource
