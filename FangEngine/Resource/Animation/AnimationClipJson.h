/**
 * @file AnimationClipJson.h
 * @brief .anim.jsonと同じ形の構造体と、それを読む関数
 */
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>


namespace fangEngine::resource
{
	/**
	 * @brief .anim.jsonに書く、クリップの再生の設定とイベント。時刻はクリップの頭からの秒
	 * @details nlohmann/jsonが読む間は標準の確保を使うため、読むときだけ使うこの構造体も標準のコンテナで持つ。
	 */
	struct AnimationClipJson
	{
		struct Event
		{
			std::string name;
			float       time = 0.0f;
		};
		struct Window
		{
			std::string name;
			float       start = 0.0f;
			float       end   = 0.0f;
		};

		bool                loop       = false; // 最後まで行ったら頭に戻る
		bool                rootMotion = false; // Rootの動きを.motionから読む
		std::vector<Event>  events;             // 足音のように、一瞬だけ起きる物
		std::vector<Window> windows;            // Hitのように、始まりから終わりまで開いている物
	};


	/** @brief .anim.jsonの中身を読む。形が違えば空を返す */
	std::optional<AnimationClipJson> ParseAnimationClipJson(std::string_view text);
} // namespace fangEngine::resource
