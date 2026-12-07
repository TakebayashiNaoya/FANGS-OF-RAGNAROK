/**
 * @file RenderView.h
 * @brief 1つのカメラから見た描画の設定
 */
#pragma once
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "CameraData.h"


namespace fangEngine::render
{
	/**
	 * @brief 1つのカメラから見た描画の設定
	 */
	class RenderView : private core::Noncopyable
	{
	public:
		void SetAspectRatio(float aspectRatio)
		{
			m_aspectRatio = aspectRatio;
			UpdateViewProjection();
		}
		void SetCamera(const CameraData& camera)
		{
			m_camera = camera;
			UpdateViewProjection();
		}
		const CameraData&   GetCamera() const { return m_camera; }
		const core::Matrix& GetViewProjection() const { return m_viewProjection; }


	private:
		/** @brief ビュー射影行列を作り直す */
		void UpdateViewProjection()
		{
			const core::Matrix view       = core::Matrix::LookAt(m_camera.position, m_camera.target, m_camera.up);
			const core::Matrix projection = core::Matrix::Perspective(m_camera.verticalFieldOfView, m_aspectRatio, m_camera.nearClip, m_camera.farClip);
			m_viewProjection = view * projection;
		}


	private:
		CameraData   m_camera{};
		float        m_aspectRatio = 1.0f;
		core::Matrix m_viewProjection{};
	};
} // namespace fangEngine::render
