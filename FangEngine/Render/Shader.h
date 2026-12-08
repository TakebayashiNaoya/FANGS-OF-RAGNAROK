/**
 * @file Shader.h
 * @brief シェーダーを読み込むクラス
 */
#pragma once
#include <d3d12.h>
#include <vector>


namespace fangEngine::render
{
	/**
	 * @brief シェーダーを読み込むクラス
	 */
	class Shader
	{
	public:
		/** @brief .csoを読み込む */
		bool Load(const wchar_t* fileName);

		D3D12_SHADER_BYTECODE GetByteCode() const;


	private:
		std::vector<char> m_byteCode; // 読んだ.csoの中身
	};
} // namespace fangEngine::render
