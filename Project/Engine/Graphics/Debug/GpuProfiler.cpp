#include "pch.h"
#include "Graphics/Debug/GpuProfiler.h"
#include "Common/LogManager.h"
using namespace GameEngine;

GpuProfiler& GpuProfiler::GetInstance() {
	static GpuProfiler sInstance;
	return sInstance;
}

void GpuProfiler::Initialize(ID3D12Device* device, ID3D12CommandQueue* queue) {
	// タイムスタンプを時間に直すための周波数を取得。使えない環境では計測しない
	if (FAILED(queue->GetTimestampFrequency(&frequency_)) || frequency_ == 0) {
		LogManager::GetInstance().Log("GpuProfiler: timestamp frequency unavailable");
		return;
	}

	// 区間ごとに開始と終了の2つを、フレームのスロットごとに持つ
	const uint32_t timestampsPerFrame = kMaxScopes * 2;
	D3D12_QUERY_HEAP_DESC heapDesc{};
	heapDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
	heapDesc.Count = timestampsPerFrame * kFrameCount;
	if (FAILED(device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(&queryHeap_)))) {
		LogManager::GetInstance().Log("GpuProfiler: failed to create timestamp query heap");
		return;
	}

	D3D12_HEAP_PROPERTIES heapProps{};
	heapProps.Type = D3D12_HEAP_TYPE_READBACK;
	D3D12_RESOURCE_DESC desc{};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = sizeof(uint64_t) * heapDesc.Count;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback_)))) {
		LogManager::GetInstance().Log("GpuProfiler: failed to create readback buffer");
		queryHeap_.Reset();
		return;
	}
	readback_->SetName(L"GpuProfilerReadback");

	// Mapしたままにして、GPUが書き終えたスロットだけを読む
	void* mapped = nullptr;
	if (FAILED(readback_->Map(0, nullptr, &mapped))) {
		queryHeap_.Reset();
		readback_.Reset();
		return;
	}
	readbackData_ = static_cast<const uint64_t*>(mapped);
}

void GpuProfiler::Finalize() {
	// CPUからは書き込んでいないので、書き込み範囲を空にして解除する
	if (readback_ && readbackData_) {
		D3D12_RANGE written{ 0, 0 };
		readback_->Unmap(0, &written);
	}
	readbackData_ = nullptr;
	readback_.Reset();
	queryHeap_.Reset();
}

uint32_t GpuProfiler::WriteTimestamp(ID3D12GraphicsCommandList* cmdList) {
	FrameData& frame = frames_[slot_];
	const uint32_t index = frame.timestampCount++;
	cmdList->EndQuery(queryHeap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, slot_ * kMaxScopes * 2 + index);
	return index;
}

void GpuProfiler::BeginFrame(ID3D12GraphicsCommandList* cmdList) {
	if (!IsAvailable()) { return; }

	// このスロットを前回使ったフレームは、GraphicsDevice::MoveToNextFrameでGPUの完了を待っている
	slot_ = FrameContext::GetFrameIndex() % kFrameCount;
	FrameData& frame = frames_[slot_];
	if (frame.resolved) {
		ReadResults(frame, slot_);
	}

	// 今フレームの記録を始める
	frame.scopes.clear();
	frame.timestampCount = 0;
	frame.resolved = false;
	depth_ = 0;
	inFrame_ = true;
	frameScope_ = BeginScope(cmdList, "Frame");
}

void GpuProfiler::EndFrame(ID3D12GraphicsCommandList* cmdList) {
	if (!IsAvailable() || !inFrame_) { return; }

	EndScope(cmdList, frameScope_);
	inFrame_ = false;

	// 書き込まれた時刻を、CPUから読めるバッファにコピーする
	FrameData& frame = frames_[slot_];
	if (frame.timestampCount == 0) { return; }
	cmdList->ResolveQueryData(queryHeap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, slot_ * kMaxScopes * 2, frame.timestampCount,
		readback_.Get(), sizeof(uint64_t) * slot_ * kMaxScopes * 2);
	frame.resolved = true;
}

uint32_t GpuProfiler::BeginScope(ID3D12GraphicsCommandList* cmdList, const char* name) {
	if (!IsAvailable() || !inFrame_) { return kInvalidScope; }
	FrameData& frame = frames_[slot_];
	if (frame.scopes.size() >= kMaxScopes) { return kInvalidScope; }

	ScopeRecord record;
	record.name = name;
	record.depth = depth_++;
	record.begin = WriteTimestamp(cmdList);
	frame.scopes.push_back(std::move(record));
	return static_cast<uint32_t>(frame.scopes.size() - 1);
}

void GpuProfiler::EndScope(ID3D12GraphicsCommandList* cmdList, uint32_t scope) {
	if (scope == kInvalidScope || !IsAvailable() || !inFrame_) { return; }
	FrameData& frame = frames_[slot_];
	if (scope >= frame.scopes.size()) { return; }

	ScopeRecord& record = frame.scopes[scope];
	record.end = WriteTimestamp(cmdList);
	record.closed = true;
	if (depth_ > 0) { --depth_; }
}

void GpuProfiler::ReadResults(FrameData& frame, uint32_t slot) {
	const uint64_t* ts = readbackData_ + slot * kMaxScopes * 2;
	const double toMs = 1000.0 / static_cast<double>(frequency_);

	// 閉じられた区間だけを、開始と終了の差からミリ秒に変換する
	latest_.clear();
	for (const ScopeRecord& record : frame.scopes) {
		if (!record.closed) { continue; }
		const uint64_t begin = ts[record.begin];
		const uint64_t end = ts[record.end];
		const float ms = end > begin ? static_cast<float>(static_cast<double>(end - begin) * toMs) : 0.0f;
		latest_.push_back({ record.name, record.depth, ms });
	}
	if (latest_.empty()) { return; }

	// フレーム全体の履歴
	frameHistory_[historyOffset_] = latest_.front().ms;
	historyOffset_ = (historyOffset_ + 1) % kHistorySize;

	// 区間の並びが変わったら平均をやり直す
	bool sameLayout = sum_.size() == latest_.size();
	for (size_t i = 0; sameLayout && i < latest_.size(); ++i) {
		sameLayout = sum_[i].name == latest_[i].name && sum_[i].depth == latest_[i].depth;
	}
	if (!sameLayout) {
		sum_ = latest_;
		for (ScopeResult& r : sum_) { r.ms = 0.0f; }
		sumCount_ = 0;
	}

	for (size_t i = 0; i < latest_.size(); ++i) {
		sum_[i].ms += latest_[i].ms;
	}
	++sumCount_;
	// 指定のフレーム数が貯まるまでは、前回の平均を表示し続ける
	if (sumCount_ < averageFrames_ && !averaged_.empty()) { return; }

	// 数フレームの平均を表示する値にする。最初の1回は待たずに出す
	averaged_ = sum_;
	const float inv = 1.0f / static_cast<float>(sumCount_);
	for (ScopeResult& r : averaged_) { r.ms *= inv; }
	for (ScopeResult& r : sum_) { r.ms = 0.0f; }
	sumCount_ = 0;
}
