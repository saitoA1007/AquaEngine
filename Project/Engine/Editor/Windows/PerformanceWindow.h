#pragma once
#include"Editor/Windows/IEditorWindow.h"
#include"Graphics/ImGui/ImGuiManager.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "Graphics/Debug/GpuProfiler.h"

namespace GameEngine {

	/// <summary>
	/// FPSとGPUの処理時間を表示するエディタウィンドウ
	/// </summary>
	class PerformanceWindow : public IEditorWindow {
	public:
		/// <summary>
		/// FPSやGPUの処理時間を表示するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "Performance"; };

	private:

		// 表に出す1区間
		struct PassRow {
			const GpuProfiler::ScopeResult* scope = nullptr;
			float selfMs = 0.0f;     // 子の区間を除いた時間
			float parentMs = 0.0f;   // 親の区間の時間
			size_t subtreeEnd = 0;   // 子孫の次の番号
			bool hasChildren = false;// 子の区間があるか
			std::string parentName;  // 親の区間の名前
			std::string path;        // 名前
		};

	private:
		// GPU時間を平均せず直近のフレームで表示するか
		bool showLatest_ = false;

		// CPUのフレーム時間の履歴(ミリ秒)。GPUの履歴と同じ長さにする
		static constexpr uint32_t kCpuHistorySize = 240;
		std::array<float, kCpuHistorySize> cpuHistory_{};
		// 次に書き込む位置。最も古い値の位置でもある
		uint32_t cpuHistoryOffset_ = 0;

		// 自分だけの時間が長い順に並べるか
		bool rankingView_ = false;   
		// ごく短い区間を隠すか
		bool hideSmallPasses_ = true;
		// 隠す区間の時間(ミリ秒)
		static constexpr float kSmallPassMs = 0.005f;

		std::vector<PassRow> passRows_;
		std::vector<size_t> rankingOrder_;

	private:

		// フレーム時間の履歴をグラフにする
		static void PlotFrameHistory(const char* id, const float* values, int count, int offset);

		// 計測結果から、自分だけの時間や子孫の範囲を求める
		void BuildPassRows(const std::vector<GpuProfiler::ScopeResult>& results);

		// 入れ子のまま表示する
		void DrawPassTree(float frameMs);
		// indexの区間と、開いていればその子孫を描く。次に描く番号を返す
		size_t DrawPassTreeRow(size_t index, float frameMs);

		// 自分だけの時間が長い順に並べて表示する
		void DrawPassRanking(float frameMs);

		// 1行の時間の列を描く
		void DrawPassColumns(const PassRow& row, float frameMs);
	};
}
