/**
 * @file ResourceManager.cpp
 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラスの実装
 */
#include "ResourceManager.h"
#include <system_error>
#include "Core/Log.h"
#include "Render/Model.h"
#include "Render/ModelData.h"
#include "Render/RenderContext.h"


namespace fangEngine::resource
{
	namespace
	{
		// 「Assets/Models」と「Assets\Models」を同じキーにする
		std::wstring ToKey(const std::filesystem::path& path)
		{
			return path.lexically_normal().make_preferred().native();
		}
	} // namespace


	ResourceManager::ResourceManager(render::RenderContext& renderContext, core::Memory& memory)
		: m_renderContext(renderContext)
		, m_memory(memory)
		, m_models(memory, core::enMemoryCategory_Asset, "ResourceManager")
	{
	}


	// unique_ptr<Model>を壊すにはModelの定義が要るため、ここで壊す
	ResourceManager::~ResourceManager()
	{
		for (const auto& model : m_models)
		{
			m_renderContext.GetGpuMemoryCounter().Subtract(core::enMemoryCategory_Asset, model.second->GetGpuMemorySize());
		}
	}


	void ResourceManager::LoadAll(const std::filesystem::path& folder)
	{
		std::error_code errorCode;
		for (std::filesystem::recursive_directory_iterator iterator(folder, errorCode), end; iterator != end; iterator.increment(errorCode))
		{
			if (iterator->path().extension() == L".fmodel") {
				LoadModel(iterator->path());
			}
		}

		if (errorCode) {
			core::LogError((L"アセットのフォルダを読めませんでした: " + folder.native()).c_str());
		}
	}


	const render::Model* ResourceManager::GetModel(const std::filesystem::path& path) const
	{
		const auto found = m_models.find(ToKey(path));
		if (found == m_models.end()) {
			core::LogError((L"読んでいないモデルです: " + path.native()).c_str());
			return nullptr;
		}
		return found->second.get();
	}


	void ResourceManager::LoadModel(const std::filesystem::path& path)
	{
		render::ModelData modelData(m_memory);
		if (render::LoadModel(path, modelData) == false) return;

		// テクスチャのコピーを1回でGPUに流す
		// Texture::Initializeはコピーを積むだけで、EndUploadが流して待つまで中身が入らないため。
		std::unique_ptr<render::Model> model(new (m_memory, core::enMemoryCategory_Asset, "Model") render::Model(m_memory));
		if (m_renderContext.BeginUpload() == false)                 return;
		if (model->Initialize(m_renderContext, modelData) == false) return;
		if (m_renderContext.EndUpload() == false)                   return;

		m_renderContext.GetGpuMemoryCounter().Add(core::enMemoryCategory_Asset, model->GetGpuMemorySize());
		m_models.emplace(ToKey(path), std::move(model));
	}
} // namespace fangEngine::resource
