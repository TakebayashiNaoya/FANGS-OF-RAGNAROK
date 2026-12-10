/**
 * @file CameraData.h
 * @brief カメラの置き方と写り方
 */
#pragma once
#include "Core/Math/Math.h"
#include "Core/Math/Vector.h"


namespace fangEngine::render
{
	/**
	 * @brief カメラの置き方と写り方
	 */
	struct CameraData
	{
		core::Vector3 position{ 0.0f, 1.5f, -3.0f };
		core::Vector3 target   = core::Vector3::ZERO;
		core::Vector3 up       = core::Vector3::UP;

		float verticalFieldOfView = core::DegreesToRadians(60.0f);
		float nearClip            = 0.1f;   // メートル
		float farClip             = 100.0f; // メートル
	};
} // namespace fangEngine::render
