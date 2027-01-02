#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

#include "Graphics/DirectX/FrameContext.h"

namespace GameEngine {

	/// <summary>
	/// タイムスタンプでGPUの処理時間を区間ごとに計測する。
	/// </summary>
	class GpuProfiler final {
	public:

		// 1区間の計測結果
		struct ScopeResult {
			std::string name; // 区間の名前
			uint32_t depth;   // 入れ子の深さ。0がフレーム全体
			float ms;         // GPU時間
		};

		// フレーム全体の時間の履歴の長さ
		static constexpr uint32_t kHistorySize = 240;

	public:
		/// <summary>
		/// インスタンスを取得
		/// </summary>
		static GpuProfiler& GetInstance();

		// 初期化。queueは計測するコマンドを実行するキュー
		void Initialize(ID3D12Device* device, ID3D12CommandQueue* queue);

		// 終了処理。GPUの完了を待ってから呼ぶ
		void Finalize();

		// フレームの計測を始める。前回このスロットで計測した結果を読む
		void BeginFrame(ID3D12GraphicsCommandList* cmdList);

		// フレームの計測を終え、結果を読み戻し用のバッファへ移す。コマンドリストを閉じる前に呼ぶ
		void EndFrame(ID3D12GraphicsCommandList* cmdList);

		// 区間の計測を始める。戻り値をEndScopeへ渡す
		uint32_t BeginScope(ID3D12GraphicsCommandList* cmdList, const char* name);
		uint32_t BeginScope(ID3D12GraphicsCommandList* cmdList, const std::string& name) { return BeginScope(cmdList, name.c_str()); }

		// 区間の計測を終える
		void EndScope(ID3D12GraphicsCommandList* cmdList, uint32_t scope);

		// 計測できる状態か
		bool IsAvailable() const { return queryHeap_ != nullptr; }

		// 平均した結果。先頭がフレーム全体で、記録した順に並ぶ
		const std::vector<ScopeResult>& GetAveragedResults() const { return averaged_; }

		// 直近のフレームの結果
		const std::vector<ScopeResult>& GetLatestResults() const { return latest_; }

		// フレーム全体の時間の履歴(ミリ秒)。historyOffsetが最も古い値
		const std::array<float, kHistorySize>& GetFrameHistory() const { return frameHistory_; }
		uint32_t GetFrameHistoryOffset() const { return historyOffset_; }

		// 平均するフレーム数
		void SetAverageFrames(uint32_t frames) { averageFrames_ = frames == 0 ? 1 : frames; }
		uint32_t GetAverageFrames() const { return averageFrames_; }

	private:

		// 記録中の区間
		struct ScopeRecord {
			std::string name;
			uint32_t depth = 0;
			uint32_t begin = 0; // 開始のタイムスタンプ番号
			uint32_t end = 0;   // 終了のタイムスタンプ番号
			bool closed = false;
		};

		// スロットごとの記録
		struct FrameData {
			std::vector<ScopeRecord> scopes;
			uint32_t timestampCount = 0;
			bool resolved = false; // 読み戻し用のバッファへ移したか
		};

	private:
		GpuProfiler() = default;
		~GpuProfiler() = default;
		GpuProfiler(const GpuProfiler&) = delete;
		GpuProfiler& operator=(const GpuProfiler&) = delete;

		// 1フレームで計測できる区間の数
		static constexpr uint32_t kMaxScopes = 128;
		// 対象外の区間
		static constexpr uint32_t kInvalidScope = UINT32_MAX;

		// タイムスタンプを書き込み、その番号を返す
		uint32_t WriteTimestamp(ID3D12GraphicsCommandList* cmdList);

		// 読めるようになった結果を集計する
		void ReadResults(FrameData& frame, uint32_t slot);

		Microsoft::WRL::ComPtr<ID3D12QueryHeap> queryHeap_;
		Microsoft::WRL::ComPtr<ID3D12Resource> readback_;
		const uint64_t* readbackData_ = nullptr;
		uint64_t frequency_ = 0;

		std::array<FrameData, kFrameCount> frames_;
		uint32_t slot_ = 0;
		uint32_t depth_ = 0;
		uint32_t frameScope_ = kInvalidScope;
		bool inFrame_ = false;

		// 平均の集計
		uint32_t averageFrames_ = 30;
		std::vector<ScopeResult> sum_;
		uint32_t sumCount_ = 0;
		std::vector<ScopeResult> averaged_;
		std::vector<ScopeResult> latest_;

		// フレーム全体の時間の履歴
		std::array<float, kHistorySize> frameHistory_{};
		uint32_t historyOffset_ = 0;
	};

	/// <summary>
	/// スコープを抜けるとGPUの区間の計測を終えるクラス
	/// </summary>
	class ScopedGpuTimer final {
	public:
		/// <summary>
		/// 区間の計測を始める。スコープを抜けると自動で計測を終える
		/// </summary>
		/// <param name="cmdList">コマンドリスト</param>
		/// <param name="name">計測する区間の名前</param>
		ScopedGpuTimer(ID3D12GraphicsCommandList* cmdList, const char* name)
			: cmdList_(cmdList), scope_(GpuProfiler::GetInstance().BeginScope(cmdList, name)) {
		}
		ScopedGpuTimer(ID3D12GraphicsCommandList* cmdList, const std::string& name)
			: ScopedGpuTimer(cmdList, name.c_str()) {
		}

		/// <summary>
		/// 区間の計測を終える
		/// </summary>
		~ScopedGpuTimer() { GpuProfiler::GetInstance().EndScope(cmdList_, scope_); }

		ScopedGpuTimer(const ScopedGpuTimer&) = delete;
		ScopedGpuTimer& operator=(const ScopedGpuTimer&) = delete;

	private:
		ID3D12GraphicsCommandList* cmdList_;
		uint32_t scope_;
	};
}
