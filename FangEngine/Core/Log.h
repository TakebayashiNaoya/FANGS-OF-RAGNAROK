/**
 * @file Log.h
 * @brief ログ出力の関数をまとめたファイル
 */
#pragma once
#include <Windows.h>


namespace fangEngine::core
{
	/** @brief LogErrorでウィンドウを出すかを切り替える */
	void SetErrorDialogEnabled(bool enabled);

	/** @brief 出力に1行出す。ウィンドウは出さない */
	void LogInfo(const wchar_t* message);

	/** @brief 出力とウィンドウにエラーを出す */
	void LogError(const wchar_t* message);

	/** @brief 失敗なら、出力とウィンドウにエラーを出す */
	bool LogIfFailed(HRESULT result, const wchar_t* message);

	/** @brief エラーを出して、ゲームを終わらせる */
	[[noreturn]] void Fatal(const wchar_t* message);

	/** @brief 失敗なら、HRESULTの値を付けてエラーを出し、ゲームを終わらせる */
	void FatalIfFailed(HRESULT result, const wchar_t* message);
} // namespace fangEngine::core
