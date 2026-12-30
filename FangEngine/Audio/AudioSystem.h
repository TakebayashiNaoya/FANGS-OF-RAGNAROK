/**
 * @file AudioSystem.h
 * @brief 音を鳴らすクラス
 */
#pragma once
#include <cassert>
#include <filesystem>
#include <string>
#include <string_view>

#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


struct ma_engine;


namespace fangEngine::audio
{
	/**
	 * @brief 音を鳴らすクラス
	 */
	class AudioSystem : public core::MemoryObject, private core::Noncopyable
	{
	public:
		static void CreateInstance(core::Memory& memory)
		{
			assert(s_instance == nullptr);
			s_instance = new (memory, core::enMemoryCategory_Audio, "AudioSystem") AudioSystem(memory);
		}
		static AudioSystem& GetInstance()
		{
			assert(s_instance != nullptr);
			return *s_instance;
		}
		static void DeleteInstance()
		{
			delete s_instance;
			s_instance = nullptr;
		}

		/** @brief フォルダの下の.wavを全部デコードして登録する */
		void LoadAll(const std::filesystem::path& folder);

		/** @brief 登録した音を2Dで鳴らす。登録していなければ止める */
		void Play(std::string_view filePath);


	private:
		AudioSystem(core::Memory& memory);
		~AudioSystem();


	private:
		static inline AudioSystem* s_instance = nullptr;

		// 管理対象
		ma_engine*					m_engine = nullptr;
		core::Vector<std::string>	m_filePaths;
	};
} // namespace fangEngine::audio
