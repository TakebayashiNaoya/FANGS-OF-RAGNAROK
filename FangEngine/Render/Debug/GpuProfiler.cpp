/**
 * @file GpuProfiler.cpp
 * @brief GPUの処理時間を計測するクラスの実装
 */
#include "GpuProfiler.h"

#include "Core/Log.h"

#include "Render/RenderContext.h"


namespace fangEngine::render
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		constexpr UINT FRAME_TIMESTAMP_COUNT     = 2; // 先頭と末尾
		constexpr UINT TIMESTAMP_COUNT_PER_FRAME = FRAME_TIMESTAMP_COUNT + enGpuSection_Num * 2; // フレームの2つの後ろに、区間ごとの始めと終わりを並べる
		constexpr UINT TIMESTAMP_COUNT           = TIMESTAMP_COUNT_PER_FRAME * RenderContext::RENDER_TARGET_COUNT;

		constexpr float MILLISECONDS_PER_SECOND = 1000.0f;

		/** @brief 区間の始めの時刻を書く場所 */
		UINT GetSectionBeginIndex(UINT frameIndex, EnGpuSection section)
		{
			return frameIndex * TIMESTAMP_COUNT_PER_FRAME + FRAME_TIMESTAMP_COUNT + static_cast<UINT>(section) * 2;
		}
	}


	void GpuProfiler::Initialize(RenderContext& renderContext)
	{
		CreateQueryHeap(renderContext.GetDevice());
		CreateReadbackBuffer(renderContext);

		HRESULT result = renderContext.GetCommandQueue()->GetTimestampFrequency(&m_timestampFrequency);
		core::FatalIfFailed(result, L"GPUの時計の速さの取得に失敗しました。");
	}


	void GpuProfiler::BeginFrame(ID3D12GraphicsCommandList* commandList, UINT frameIndex)
	{
		ReadFrameMilliseconds(frameIndex);
		m_isSectionWritten.fill(false);

		// 測る処理の先頭でタイムスタンプを取る
		commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, frameIndex * TIMESTAMP_COUNT_PER_FRAME);
	}


	void GpuProfiler::EndFrame(ID3D12GraphicsCommandList* commandList, UINT frameIndex)
	{
		UINT firstTimestampIndex = frameIndex * TIMESTAMP_COUNT_PER_FRAME;

		// 書いていない時刻を写すと値が決まらないため、通らなかった区間は始めと終わりを同じ所に書いて0にする
		for (UINT section = 0; section < enGpuSection_Num; ++section) {
			if (m_isSectionWritten[section]) continue;
			const UINT beginIndex = GetSectionBeginIndex(frameIndex, static_cast<EnGpuSection>(section));
			commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, beginIndex);
			commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, beginIndex + 1);
		}

		// 測る処理の末尾でタイムスタンプを取る
		commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstTimestampIndex + 1);
		// 読み戻しのバッファへ写す
		commandList->ResolveQueryData(
			m_queryHeap.Get(),
			D3D12_QUERY_TYPE_TIMESTAMP,
			firstTimestampIndex,
			TIMESTAMP_COUNT_PER_FRAME,
			m_readbackBuffer.Get(),
			sizeof(UINT64) * firstTimestampIndex
		);
	}


	void GpuProfiler::BeginSection(ID3D12GraphicsCommandList* commandList, UINT frameIndex, EnGpuSection section)
	{
		commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, GetSectionBeginIndex(frameIndex, section));
	}


	void GpuProfiler::EndSection(ID3D12GraphicsCommandList* commandList, UINT frameIndex, EnGpuSection section)
	{
		commandList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, GetSectionBeginIndex(frameIndex, section) + 1);
		m_isSectionWritten[section] = true;
	}


	void GpuProfiler::CreateQueryHeap(ID3D12Device* device)
	{
		D3D12_QUERY_HEAP_DESC queryHeapDesc{};
		queryHeapDesc.Type  = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
		queryHeapDesc.Count = TIMESTAMP_COUNT;

		HRESULT result = device->CreateQueryHeap(&queryHeapDesc, IID_PPV_ARGS(&m_queryHeap));
		core::FatalIfFailed(result, L"クエリヒープの作成に失敗しました。");
	}


	void GpuProfiler::CreateReadbackBuffer(RenderContext& renderContext)
	{
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
		resourceDesc.Width            = sizeof(UINT64) * TIMESTAMP_COUNT;
		resourceDesc.Height           = 1;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = DXGI_FORMAT_UNKNOWN;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		HRESULT result = renderContext.CreateResource(core::enMemoryCategory_Debug, D3D12_HEAP_TYPE_READBACK, resourceDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, m_readbackBuffer);
		core::FatalIfFailed(result, L"読み出し用バッファの作成に失敗しました。");
	}


	void GpuProfiler::ReadFrameMilliseconds(UINT frameIndex)
	{
		UINT firstTimestampIndex = frameIndex * TIMESTAMP_COUNT_PER_FRAME;

		D3D12_RANGE readRange{};
		readRange.Begin = sizeof(UINT64) * firstTimestampIndex;
		readRange.End   = readRange.Begin + sizeof(UINT64) * TIMESTAMP_COUNT_PER_FRAME;

		void* mappedData = nullptr;
		HRESULT result = m_readbackBuffer.Get()->Map(0, &readRange, &mappedData);
		if (core::LogIfFailed(result, L"読み戻しのバッファを開けませんでした。")) return;

		const UINT64* timestamps = static_cast<const UINT64*>(mappedData);
		const auto toMilliseconds = [this](UINT64 begin, UINT64 end) {
			const double elapsedSeconds = static_cast<double>(end - begin) / static_cast<double>(m_timestampFrequency);
			return static_cast<float>(elapsedSeconds * MILLISECONDS_PER_SECOND); // 秒をミリ秒に変換
		};
		m_frameMilliseconds = toMilliseconds(timestamps[firstTimestampIndex], timestamps[firstTimestampIndex + 1]);
		for (UINT section = 0; section < enGpuSection_Num; ++section) {
			const UINT beginIndex = GetSectionBeginIndex(frameIndex, static_cast<EnGpuSection>(section));
			m_sectionMilliseconds[section] = toMilliseconds(timestamps[beginIndex], timestamps[beginIndex + 1]);
		}

		D3D12_RANGE writtenRange{}; // CPUは書いていないため、範囲は空にする
		m_readbackBuffer.Get()->Unmap(0, &writtenRange);
	}

#else

	// Releaseでは計測しないため、何もしない関数を用意する
	void GpuProfiler::Initialize(RenderContext&) {}
	void GpuProfiler::BeginFrame(ID3D12GraphicsCommandList*, UINT) {}
	void GpuProfiler::EndFrame(ID3D12GraphicsCommandList*, UINT) {}
	void GpuProfiler::BeginSection(ID3D12GraphicsCommandList*, UINT, EnGpuSection) {}
	void GpuProfiler::EndSection(ID3D12GraphicsCommandList*, UINT, EnGpuSection) {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
