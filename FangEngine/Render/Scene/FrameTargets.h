/**
 * @file FrameTargets.h
 * @brief 1フレームの描き先を、使う順にまとめた構造体
 */
#pragma once
#include "GBufferTarget.h"


namespace fangEngine::render
{
	/**
	 * @brief 1フレームの描き先を、使う順にまとめた構造体
	 * 持つのはRenderingEngine。パスはここから描き先を取る。
	 */
	struct FrameTargets
	{
		GBufferTarget gBufferTarget; // モデルの素材
	};
} // namespace fangEngine::render
