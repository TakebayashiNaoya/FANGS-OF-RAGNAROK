/**
 * @file AnimationSetJson.h
 * @brief .animset.jsonと同じ形の構造体と、それを読む関数
 */
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>


namespace fangEngine::resource
{
	/**
	 * @brief .animset.jsonの中身。パスは.animset.jsonのフォルダからの相対パス
	 * @details nlohmann/jsonが読む間は標準の確保を使うため、読むときだけ使うこの構造体も標準のコンテナで持つ。
	 */
	struct AnimationSetJson
	{
		struct Sample
		{
			std::string clip;                 // クリップのパス
			float       value         = 0.0f; // ブレンドの軸の値。1本だけのステートでは使わない
			float       phase         = 0.0f; // 足の運びをそろえる基準の再生位置。狼は左後ろ足が着く割合
			float       distanceScale = 1.0f; // ルートモーションの移動に掛ける倍率。同じクリップをステートごとに違う距離で使うため
		};
		struct State
		{
			std::string         name;
			float               speed = 1.0f; // 再生の速さの倍率
			std::vector<Sample> samples;      // 軸の値の小さい順
		};

		std::string        skeleton; // 骨格のパス
		std::vector<State> states;
	};


	/** @brief .animset.jsonの中身を読む。形が違えば空を返す */
	std::optional<AnimationSetJson> ParseAnimationSetJson(std::string_view text);
} // namespace fangEngine::resource
