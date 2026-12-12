/**
 * @file ResourceManager.cpp
 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラスの実装
 */
#include "ResourceManager.h"
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Animation/Skeleton.h"
#include "Core/Log.h"
#include "Resource/Model/Model.h"
#include "Resource/Model/ModelData.h"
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


		// 表から引く。読んでいなければ止める
		template <typename T>
		const T& Find(const core::UnorderedMap<std::wstring, std::unique_ptr<T>>& table, const std::filesystem::path& path, const wchar_t* message)
		{
			const auto found = table.find(ToKey(path));
			if (found == table.end()) {
				core::Fatal((message + path.native()).c_str());
			}
			return *found->second;
		}


		// 「.animset.json」のように点が2つある拡張子は、extension()では最後の「.json」しか取れないため、名前の末尾で見る
		bool EndsWith(const std::filesystem::path& path, std::wstring_view suffix)
		{
			const std::wstring& name = path.native();
			return name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
		}
	} // namespace


	ResourceManager::ResourceManager(render::RenderContext& renderContext, core::Memory& memory)
		: m_renderContext(renderContext)
		, m_memory(memory)
		, m_models(memory, core::enMemoryCategory_Asset, "ResourceManager")
		, m_skeletons(memory, core::enMemoryCategory_Animation, "ResourceManager")
		, m_animationClips(memory, core::enMemoryCategory_Animation, "ResourceManager")
		, m_animationSets(memory, core::enMemoryCategory_Animation, "ResourceManager")
	{
	}


	// unique_ptr<Model>などを壊すには中身の定義が要るため、ここで壊す
	ResourceManager::~ResourceManager() = default;


	void ResourceManager::LoadAll(const std::filesystem::path& folder)
	{
		std::error_code errorCode;
		std::filesystem::recursive_directory_iterator files(folder, errorCode);
		if (errorCode) {
			core::Fatal((L"アセットのフォルダを読めませんでした: " + folder.native()).c_str());
		}

		// 1回目: モデル、骨格、クリップを読む
		std::vector<std::filesystem::path> animationSetPaths;
		for (const std::filesystem::directory_entry& entry : files) {
			const std::filesystem::path& path = entry.path();
			if (path.extension() == L".fmodel") {
				LoadModel(path);
			}
			else if (path.extension() == L".skeleton") {
				std::unique_ptr<resource::Skeleton> skeleton(new (m_memory, core::enMemoryCategory_Animation, "Skeleton") resource::Skeleton(m_memory));
				skeleton->Load(path);
				m_skeletons.emplace(ToKey(path), std::move(skeleton));
			}
			else if (path.extension() == L".anim") {
				std::unique_ptr<resource::AnimationClip> clip(new (m_memory, core::enMemoryCategory_Animation, "AnimationClip") resource::AnimationClip(m_memory));
				clip->Load(path);
				m_animationClips.emplace(ToKey(path), std::move(clip));
			}
			else if (EndsWith(path, L".animset.json")) {
				animationSetPaths.push_back(path);
			}
		}

		// 2回目: アニメーションセットを読む。骨格とクリップを表から引くため、ほかを全部読んでから読む
		for (const std::filesystem::path& path : animationSetPaths) {
			LoadAnimationSet(path);
		}
	}


	const resource::Model& ResourceManager::GetModel(const std::filesystem::path& path) const
	{
		return Find(m_models, path, L"読んでいないモデルです: ");
	}


	const resource::Skeleton& ResourceManager::GetSkeleton(const std::filesystem::path& path) const
	{
		return Find(m_skeletons, path, L"読んでいない骨格です: ");
	}


	const resource::AnimationClip& ResourceManager::GetAnimationClip(const std::filesystem::path& path) const
	{
		return Find(m_animationClips, path, L"読んでいないクリップです: ");
	}


	const resource::AnimationSet& ResourceManager::GetAnimationSet(const std::filesystem::path& path) const
	{
		return Find(m_animationSets, path, L"読んでいないアニメーションセットです: ");
	}


	void ResourceManager::LoadModel(const std::filesystem::path& path)
	{
		resource::ModelData modelData(m_memory);
		resource::LoadModel(path, modelData);

		// テクスチャのコピーを1回でGPUに流す
		// Texture::Initializeはコピーを積むだけで、EndUploadが流して待つまで中身が入らないため。
		std::unique_ptr<resource::Model> model(new (m_memory, core::enMemoryCategory_Asset, "Model") resource::Model(m_memory));
		if (m_renderContext.BeginUpload() == false) return;
		model->Initialize(m_renderContext, modelData);
		if (m_renderContext.EndUpload() == false) return;

		m_models.emplace(ToKey(path), std::move(model));
	}


	void ResourceManager::LoadAnimationSet(const std::filesystem::path& path)
	{
		// .animset.jsonを読む
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"アニメーションセットのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		const std::optional<resource::AnimationSetDescription> description = resource::ParseAnimationSet(text);
		if (description.has_value() == false) {
			core::Fatal((L"アニメーションセットを読めませんでした: " + path.native()).c_str());
		}

		// 骨格とクリップを表から引く。パスは.animset.jsonのフォルダからの相対パス
		const std::filesystem::path folder = path.parent_path();
		const resource::Skeleton& skeleton = GetSkeleton(folder / std::filesystem::path(description->skeleton));
		std::vector<std::vector<const resource::AnimationClip*>> clips;
		for (const resource::AnimationSetDescription::State& state : description->states) {
			std::vector<const resource::AnimationClip*>& stateClips = clips.emplace_back();
			for (const resource::AnimationSetDescription::Sample& sample : state.samples) {
				stateClips.push_back(&GetAnimationClip(folder / std::filesystem::path(sample.clip)));
			}
		}

		std::unique_ptr<resource::AnimationSet> animationSet(new (m_memory, core::enMemoryCategory_Animation, "AnimationSet") resource::AnimationSet(m_memory));
		animationSet->Initialize(skeleton, *description, clips);
		m_animationSets.emplace(ToKey(path), std::move(animationSet));
	}
} // namespace fangEngine::resource
