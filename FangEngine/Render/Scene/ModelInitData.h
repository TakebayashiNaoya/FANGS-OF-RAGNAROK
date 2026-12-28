/**
 * @file ModelInitData.h
 * @brief モデルを一覧に載せるときに決める値
 */
#pragma once


namespace fangEngine::resource
{
	class Model;
} // namespace fangEngine::resource


namespace fangEngine::render
{
	/**
	 * @brief モデルを一覧に載せるときに決める値
	 * @details 作ったあとはModelRenderのSet系で替える。トランスフォームは作ったあとSetTransformで書く。
	 */
	struct ModelInitData
	{
		const resource::Model* model              = nullptr; // 描くモデル
		bool                   isForwardRendering = false;   // 不透明でもフォワードで描くか
		bool                   isVisible          = true;    // 描くか
		float                  metallicOffset     = 0.0f;    // 金属らしさに足す値
		float                  roughnessOffset    = 0.0f;    // 表面の粗さに足す値
	};
} // namespace fangEngine::render
