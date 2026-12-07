/**
 * @file CpuProfiler.h
 * @brief CPUの処理時間を計測するクラス
 */
#pragma once
#include <chrono>


namespace fangEngine::render
{
	/**
	 * @brief CPUの処理時間を計測するクラス
	 */
	class CpuProfiler
	{
	public:
		/** @brief 1フレームの計測の始めと終わり */
		void BeginFrame();
		void EndFrame();

		inline float GetFrameMilliseconds() const { return m_frameMilliseconds; }


	private:
		std::chrono::steady_clock::time_point m_frameStartTime;           // 待ちのあとでCPUの処理を始めた時刻
		float                                 m_frameMilliseconds = 0.0f; // 直前のフレームのCPU処理の時間
	};
} // namespace fangEngine::render
