/**
 * @file Log.cpp
 * @brief ログ出力の実装
 */
#include "Log.h"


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
} // namespace fangEngine::core
