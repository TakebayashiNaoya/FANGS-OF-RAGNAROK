/**
 * @file Main.cpp
 * @brief テストを実行するメイン関数
 * @details doctestが登録されたテストを全部実行し、1つでも落ちれば0以外を返す。
 * ビルド後のイベントで実行するため、テストが落ちるとビルドが止まる。
 */
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
