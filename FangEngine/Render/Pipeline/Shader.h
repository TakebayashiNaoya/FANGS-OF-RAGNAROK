/**
 * @file Shader.h
 * @brief シェーダーを読み込むクラス
 */
#pragma once
#include <d3d12.h>

#include "Core/Memory/StlAllocator.h"


namespace fangEngine::render
{
	/**
	 * @brief シェーダーを読み込むクラス
	 */
	class Shader
	{
	public:
		explicit Shader(core::EnMemoryCategory category)
			: m_byteCode(category, "Shader")
		{}

		/** @brief .csoを読み込む */
		void Load(const wchar_t* fileName);

		D3D12_SHADER_BYTECODE GetByteCode() const;


	private:
		core::Vector<char> m_byteCode; // 読んだ.csoの中身
	};
} // namespace fangEngine::render
