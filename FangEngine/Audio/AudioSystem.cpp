/**
 * @file AudioSystem.cpp
 * @brief 音を鳴らすクラスの実装
 */
#include "AudioSystem.h"

#include <algorithm>
#include <system_error>

#include <miniaudio.h>

#include "Core/Log.h"
#include "Core/Memory/Memory.h"


namespace fangEngine::audio
{
	namespace
	{
		constexpr const char*		MINIAUDIO_TAG		= "miniaudio";
		constexpr const wchar_t*	SOUND_EXTENSION		= L".wav";


		// miniaudioの確保をMemoryに通す
		void* Allocate(size_t size, void* userData)
		{
			return static_cast<core::Memory*>(userData)->MallocMemory(size, core::enMemoryCategory_Audio, MINIAUDIO_TAG);
		}


		void* Reallocate(void* block, size_t size, void* userData)
		{
			return static_cast<core::Memory*>(userData)->ReallocMemory(block, size, core::enMemoryCategory_Audio, MINIAUDIO_TAG);
		}


		void Free(void* block, void*)
		{
			core::Memory::FreeMemory(block);
		}


		/** @brief 書き方が違っても同じ音に当たるよう、区切りを「/」にそろえる */
		std::string ToKey(const std::filesystem::path& path)
		{
			return path.lexically_normal().generic_string();
		}
	} // namespace


	AudioSystem::AudioSystem(core::Memory& memory)
		: m_filePaths(memory, core::enMemoryCategory_Audio, "AudioSystem")
	{
		ma_engine_config config = ma_engine_config_init();
		config.allocationCallbacks.pUserData = &memory;
		config.allocationCallbacks.onMalloc  = Allocate;
		config.allocationCallbacks.onRealloc = Reallocate;
		config.allocationCallbacks.onFree    = Free;

		m_engine = static_cast<ma_engine*>(memory.MallocMemory(sizeof(ma_engine), core::enMemoryCategory_Audio, "AudioSystem"));
		if (ma_engine_init(&config, m_engine) != MA_SUCCESS) {
			core::Fatal(L"miniaudioのエンジンを作れませんでした。");
		}
	}


	AudioSystem::~AudioSystem()
	{
		// 登録した音と鳴っている音は、エンジンが片付ける
		ma_engine_uninit(m_engine);
		core::Memory::FreeMemory(m_engine);
	}


	void AudioSystem::LoadAll(const std::filesystem::path& folder)
	{
		std::error_code errorCode;
		std::filesystem::recursive_directory_iterator files(folder, errorCode);
		if (errorCode) {
			core::Fatal((L"音のフォルダを読めませんでした: " + folder.native()).c_str());
		}

		ma_resource_manager* resourceManager = ma_engine_get_resource_manager(m_engine);
		for (const std::filesystem::directory_entry& entry : files) {
			if (entry.path().extension() != SOUND_EXTENSION) continue;

			std::string filePath = ToKey(entry.path());
			if (ma_resource_manager_register_file(resourceManager, filePath.c_str(), MA_RESOURCE_MANAGER_DATA_SOURCE_FLAG_DECODE) != MA_SUCCESS) {
				core::Fatal((L"音を読めませんでした: " + entry.path().native()).c_str());
			}
			m_filePaths.push_back(std::move(filePath));
		}
	}


	void AudioSystem::Play(std::string_view filePath)
	{
		// 登録した物と同じ文字列で鳴らさないと、miniaudioはディスクから読み直す
		const std::string key = ToKey(filePath);
		auto found = std::find(m_filePaths.begin(), m_filePaths.end(), key);
		if (found == m_filePaths.end()) {
			core::Fatal((L"登録していない音を鳴らしました: " + std::filesystem::path(filePath).native()).c_str());
		}

		ma_engine_play_sound(m_engine, found->c_str(), nullptr);
	}
} // namespace fangEngine::audio
