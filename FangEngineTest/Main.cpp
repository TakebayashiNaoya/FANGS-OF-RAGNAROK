/**
 * @file Main.cpp
 * @brief テストを実行するメイン関数
 * @details doctestが登録されたテストを全部実行し、1つでも落ちれば0以外を返す。
 * ビルド後のイベントで実行するため、テストが落ちるとビルドが止まる。
 */
#define DOCTEST_CONFIG_IMPLEMENT
#include "Core/Log.h"
#include "doctest.h"


int main(int argc, char** argv)
{
	// ウィンドウが出ると、OKを押すまでビルドが止まるため
	fangEngine::core::SetErrorDialogEnabled(false);

	doctest::Context context(argc, argv);
	return context.run();
}
