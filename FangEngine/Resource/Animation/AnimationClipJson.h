/**
 * @file AnimationClipJson.h
 * @brief .anim.jsonと同じ形の構造体と、それを読む関数
 */
#pragma once
#include <optional>
#include <string_view>


namespace fangEngine::resource
{
	/**
	 * @brief .anim.jsonに書く、クリップの再生の設定
	 */
	struct AnimationClipJson
	{
		bool loop       = false; // 最後まで行ったら頭に戻る
		bool rootMotion = false; // Rootの動きを.motionから読む
	};


	/** @brief .anim.jsonの中身を読む。形が違えば空を返す */
	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text);
} // namespace fangEngine::resource
