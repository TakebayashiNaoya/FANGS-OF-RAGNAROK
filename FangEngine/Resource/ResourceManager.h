/**
 * @file ResourceManager.h
 * @brief 種類ごとのバンクを並べて持ち、ファイルを読ませるクラス
 */
#pragma once
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>

#include "Core/Log.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "Resource/ResourceBank.h"
#include "Resource/Texture/Texture.h"
#include "Resource/Model/Model.h"
#include "Resource/Animation/AnimationResource.h"
#include "Resource/UI/UILayout.h"


namespace fangEngine::render
{
	class RenderContext;
}


namespace fangEngine::resource
{
	/**
	 * @brief 種類ごとのバンクを並べて持ち、ファイルを読ませるクラス
	 * @details エンジンのバンクをメンバの並び順に、そのあとゲームのバンクを足した順に読み、逆の順に壊す。
	 */
	class ResourceManager : private core::Noncopyable
	{
	public:
		ResourceManager(render::RenderContext& renderContext, core::Memory& memory);

		/** @brief ゲームのバンクを足した逆の順に壊す。後のバンクは先のバンクの物を指しているため */
		~ResourceManager();

		/** @brief ゲームのバンクをT(memory, args...)で作って足す。同じ型か同じ拡張子のバンクがあれば止める */
		template <typename T, typename... Args> T& AddResourceBank(Args&&... args);

		/** @brief 足したゲームのバンクを型で引く。なければ止める */
		template <typename T> const T& FindResourceBank() const;

		/** @brief フォルダの下のファイルを、エンジンのバンク ➡ ゲームのバンクの順に、拡張子の合うバンクに読ませる */
		void LoadAll(const std::filesystem::path& folder);

		const Model& GetModel(const std::filesystem::path& path) const { return m_modelBank.Find(path); }
		const AnimationSet& GetAnimationSet(const std::filesystem::path& path) const { return m_animationSetBank.Find(path); }
		const UILayout& GetUILayout(const std::filesystem::path& path) const { return m_uiLayoutBank.Find(path); }


	private:
		/** @brief 足したゲームのバンクを型で引く。なければnullptr */
		template <typename T> const T* SearchResourceBank() const;

		/** @brief エンジンのバンクを、読む順に並べて返す */
		std::array<IResourceBank*, 6> GetEngineBanks();

		/** @brief 同じ拡張子のバンクがあれば止める。1つのファイルを2つのバンクが読むことになるため */
		void CheckExtension(const IResourceBank& bank);


	private:
		core::Memory&     m_memory;

		// エンジンのバンク。引く相手が先に来る順に並べる。読むのもこの順
		TextureBank       m_textureBank;		// .dds
		ModelBank         m_modelBank;			// .fmodel
		SkeletonBank      m_skeletonBank;		// .skeleton
		AnimationClipBank m_animationClipBank;	// .anim
		AnimationSetBank  m_animationSetBank;	// .animset.json
		UILayoutBank      m_uiLayoutBank;		// .layout.json

		core::Vector<std::unique_ptr<IResourceBank>> m_gameBanks; // ゲームが足した順。エンジンのバンクのあとに読む
	};


	template <typename T, typename... Args> T& ResourceManager::AddResourceBank(Args&&... args)
	{
		static_assert(std::is_base_of_v<IResourceBank, T>, "IResourceBankの派生クラスを指定してください");

		// 同じ型を2つ足すと、FindResourceBankでどちらを引くか決まらない
		if (SearchResourceBank<T>() != nullptr) {
			const std::string name = typeid(T).name();
			const std::wstring text = L"同じバンクを2回足しています: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}

		std::unique_ptr<IResourceBank> bank(new (m_memory, core::enMemoryCategory_Asset, "ResourceManager") T(m_memory, std::forward<Args>(args)...));
		CheckExtension(*bank);
		T* ptr = static_cast<T*>(bank.get());
		m_gameBanks.push_back(std::move(bank));
		return *ptr;
	}


	template <typename T> const T& ResourceManager::FindResourceBank() const
	{
		const T* found = SearchResourceBank<T>();
		if (found == nullptr) {
			const std::string name = typeid(T).name();
			const std::wstring text = L"足していないバンクです: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}
		return *found;
	}


	template <typename T> const T* ResourceManager::SearchResourceBank() const
	{
		static_assert(std::is_base_of_v<IResourceBank, T>, "IResourceBankの派生クラスを指定してください");
		for (const std::unique_ptr<IResourceBank>& bank : m_gameBanks) {
			if (const T* found = dynamic_cast<const T*>(bank.get())) return found;
		}
		return nullptr;
	}
} // namespace fangEngine::resource
