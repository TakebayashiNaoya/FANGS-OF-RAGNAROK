/**
 * @file Log.cpp
 * @brief ログ出力の実装
 */
#include "Log.h"

#include <cstdio>
#include <cstdlib>
#include <iterator>


namespace fangEngine::core
{
	namespace
	{
		bool g_isErrorDialogEnabled = true;
	} // namespace


	void SetErrorDialogEnabled(bool enabled)
	{
		g_isErrorDialogEnabled = enabled;
	}


	void LogInfo(const wchar_t* message)
	{
		OutputDebugStringW(message);
		OutputDebugStringW(L"\n");
	}


	void LogError(const wchar_t* message)
	{
		OutputDebugStringW(message);
		OutputDebugStringW(L"\n");
		if (g_isErrorDialogEnabled) {
			MessageBoxW(nullptr, message, L"FangEngine", MB_OK | MB_ICONERROR);
		}
	}


	bool LogIfFailed(HRESULT result, const wchar_t* message)
	{
		if (FAILED(result)) {
			LogError(message);
			return true;
		}
		return false;
	}


	void Fatal(const wchar_t* message)
	{
		LogError(message);

		// デバッガーで見ているときは、呼んだ所までさかのぼれるようにここで止める
		if (IsDebuggerPresent()) {
			__debugbreak();
		}

		// std::exitだとstaticの物だけが壊れ、中途半端になるため、片付けはOSに任せる
		std::_Exit(EXIT_FAILURE);
	}


	void FatalIfFailed(HRESULT result, const wchar_t* message)
	{
		if (SUCCEEDED(result)) return;

		wchar_t text[512];
		std::swprintf(text, std::size(text), L"%ls\n(HRESULT 0x%08X)", message, static_cast<unsigned int>(result));
		Fatal(text);
	}
} // namespace fangEngine::core
