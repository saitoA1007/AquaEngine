#include "pch.h"
#include"Editor/Windows/PerformanceWindow.h"
#include"Common/FpsCounter.h"
#include"Graphics/Debug/GpuProfiler.h"
#include <algorithm>
#include <numeric>

using namespace GameEngine;

namespace {
    // フレームに占める割合で色を変え、重い区間を目立たせる
    ImVec4 HeatColor(float share) {
        // フレーム全体に占める割合が大きい処理ほど、目立つ色にする
        if (share >= 0.25f) { return { 1.0f,0.42f,0.38f,1.0f }; }
        if (share >= 0.10f) { return { 1.0f,0.68f,0.30f,1.0f }; }
        if (share >= 0.03f) { return { 0.95f,0.90f,0.45f,1.0f }; }
        return ImGui::GetStyleColorVec4(ImGuiCol_Text);
    }

    // 列の右端に寄せて数値を描く
    void TextRight(const ImVec4& color, const char* format, float value) {
        char text[32];
        snprintf(text, sizeof(text), format, value);
        const float width = ImGui::CalcTextSize(text).x;
        const float avail = ImGui::GetContentRegionAvail().x;
        if (avail > width) { ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - width); }
        ImGui::TextColored(color, "%s", text);
    }
}

void PerformanceWindow::PlotFrameHistory(const char* id, const float* values, int count, int offset) {
    // 一番大きい値が上端に張り付かないよう、1割の余裕を持たせる
    const float maxValue = *std::max_element(values, values + count);
    char overlay[32];
    snprintf(overlay, sizeof(overlay), "max %.2f ms", maxValue);
    ImGui::PlotLines(id, values, count, offset, overlay, 0.0f, (std::max)(maxValue * 1.1f, 0.1f), { -1.0f,60.0f });
}

void PerformanceWindow::Draw(bool& isOpen) {
    ImGui::Begin("Performance", &isOpen);

    // CPU
    ImGui::SeparatorText("CPU");
    const float cpuMs = FpsCounter::GetMeasuredDeltaTime() * 1000.0f;
    ImGui::Text("FPS : %.1f", FpsCounter::GetFps());
    ImGui::Text("Frame : %.2f ms", cpuMs);
    ImGui::Text("DeltaTime(Fixed) : %f", FpsCounter::GetDeltaTime());
    ImGui::Text("FpsCount : %d", FpsCounter::GetFrameCount());

    // フレーム時間の履歴。このウィンドウを開いている間だけ記録する
    cpuHistory_[cpuHistoryOffset_] = cpuMs;
    cpuHistoryOffset_ = (cpuHistoryOffset_ + 1) % kCpuHistorySize;
    PlotFrameHistory("##CpuFrame", cpuHistory_.data(), static_cast<int>(kCpuHistorySize), static_cast<int>(cpuHistoryOffset_));

    // GPU
    ImGui::SeparatorText("GPU");
    GpuProfiler& profiler = GpuProfiler::GetInstance();
    if (!profiler.IsAvailable()) {
        ImGui::TextDisabled("GPU timestamps are not available");
        ImGui::End();
        return;
    }

    const auto& results = showLatest_ ? profiler.GetLatestResults() : profiler.GetAveragedResults();
    if (results.empty()) {
        ImGui::TextDisabled("Measuring...");
        ImGui::End();
        return;
    }

    // フレーム全体
    const float gpuFrameMs = results.front().ms;
    ImGui::Text("Frame : %.3f ms", gpuFrameMs);
    // GPUの時間がCPUの1フレームに近ければGPUが律速している
    if (cpuMs > 0.0f) {
        ImGui::SameLine();
        ImGui::TextDisabled("(%.0f%% of CPU frame)", gpuFrameMs / cpuMs * 100.0f);
    }

    // フレーム全体の履歴
    const auto& history = profiler.GetFrameHistory();
    PlotFrameHistory("##GpuFrame", history.data(), static_cast<int>(history.size()),
        static_cast<int>(profiler.GetFrameHistoryOffset()));

    // 表示の設定
    ImGui::Checkbox("Latest frame", &showLatest_);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Off: average of several frames");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(showLatest_);
    int averageFrames = static_cast<int>(profiler.GetAverageFrames());
    ImGui::SetNextItemWidth(120.0f);
    if (ImGui::SliderInt("Average", &averageFrames, 1, 120)) {
        profiler.SetAverageFrames(static_cast<uint32_t>(averageFrames));
    }
    ImGui::EndDisabled();

    // 区間ごとの時間
    ImGui::SeparatorText("GPU passes");
    if (ImGui::RadioButton("Tree", !rankingView_)) { rankingView_ = false; }
    ImGui::SameLine();
    if (ImGui::RadioButton("Ranking", rankingView_)) { rankingView_ = true; }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Passes sorted by self time (time excluding child passes)");
    }
    ImGui::SameLine();
    ImGui::Checkbox("Hide tiny", &hideSmallPasses_);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Hide passes shorter than %.3f ms", kSmallPassMs);
    }

    BuildPassRows(results);
    if (rankingView_) {
        DrawPassRanking(gpuFrameMs);
    } else {
        DrawPassTree(gpuFrameMs);
    }

    // 色の目安
    ImGui::TextColored(HeatColor(0.25f), "25%%+");
    ImGui::SameLine();
    ImGui::TextColored(HeatColor(0.10f), "10%%+");
    ImGui::SameLine();
    ImGui::TextColored(HeatColor(0.03f), "3%%+");
    ImGui::SameLine();
    ImGui::TextDisabled("of GPU frame. Results arrive %u frames late.", kFrameCount);

    ImGui::End();
}

void PerformanceWindow::BuildPassRows(const std::vector<GpuProfiler::ScopeResult>& results) {
    passRows_.assign(results.size(), {});
    std::vector<size_t> parents; // 今たどっている親の番号
    for (size_t i = 0; i < results.size(); ++i) {
        const GpuProfiler::ScopeResult& r = results[i];
        // 同じ深さ以上の区間を取り除き、スタックの一番上を親にする
        while (parents.size() > r.depth) { parents.pop_back(); }

        // 子の時間を親から引いていき、親自身だけの時間を求める
        PassRow& row = passRows_[i];
        row.scope = &r;
        row.selfMs = r.ms;
        if (!parents.empty()) {
            PassRow& parent = passRows_[parents.back()];
            parent.selfMs -= r.ms;
            row.parentMs = parent.scope->ms;
            row.parentName = parent.scope->name;
            row.path = parent.path + " > " + r.name;
        } else {
            row.path = r.name;
        }
        parents.push_back(i);
    }

    // 子孫の範囲。深さが自分以下になる手前まで
    for (size_t i = 0; i < passRows_.size(); ++i) {
        size_t end = i + 1;
        while (end < passRows_.size() && passRows_[end].scope->depth > passRows_[i].scope->depth) { ++end; }
        passRows_[i].subtreeEnd = end;
        passRows_[i].hasChildren = end > i + 1;
        // タイムスタンプの誤差で負にならないようにする
        passRows_[i].selfMs = (std::max)(passRows_[i].selfMs, 0.0f);
    }
}

void PerformanceWindow::DrawPassColumns(const PassRow& row, float frameMs) {
    const float share = frameMs > 0.0f ? row.scope->ms / frameMs : 0.0f;
    const ImVec4 color = HeatColor(share);

    // 全体の時間
    ImGui::TableSetColumnIndex(1);
    TextRight(color, "%.3f", row.scope->ms);
    // 自分だけの時間。子が無ければ全体と同じなので薄く出す
    ImGui::TableSetColumnIndex(2);
    const float selfShare = frameMs > 0.0f ? row.selfMs / frameMs : 0.0f;
    TextRight(row.hasChildren ? HeatColor(selfShare) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), "%.3f", row.selfMs);
    // フレームに占める割合
    ImGui::TableSetColumnIndex(3);
    char percent[16];
    snprintf(percent, sizeof(percent), "%.1f%%", share * 100.0f);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, { color.x * 0.7f,color.y * 0.7f,color.z * 0.7f,1.0f });
    ImGui::ProgressBar(share, { -1.0f,0.0f }, percent);
    ImGui::PopStyleColor();
}

namespace {
    // 表の列を用意する
    bool BeginPassTable(const char* id, const char* firstColumn, size_t rowCount) {
        const ImGuiTableFlags flags = ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuterH |
            ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoBordersInBody;
        // 行数に合わせた高さにし、多いときはスクロールさせる
        const float lines = static_cast<float>((std::min)(rowCount, size_t{ 20 }) + 1);
        const float height = ImGui::GetFrameHeightWithSpacing() * lines + ImGui::GetStyle().CellPadding.y * 2.0f;
        if (!ImGui::BeginTable(id, 4, flags, { 0.0f,height })) { return false; }
        const float numberWidth = ImGui::CalcTextSize("000.000").x;
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(firstColumn, ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide);
        ImGui::TableSetupColumn("Total ms", ImGuiTableColumnFlags_WidthFixed, numberWidth * 1.3f);
        ImGui::TableSetupColumn("Self ms", ImGuiTableColumnFlags_WidthFixed, numberWidth * 1.3f);
        ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthFixed, numberWidth * 1.6f);
        ImGui::TableHeadersRow();
        return true;
    }

    // 行にマウスを乗せたときの詳細
    void PassTooltip(const std::string& path, float ms, float selfMs, float parentMs, float frameMs) {
        if (!ImGui::IsItemHovered()) { return; }
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(path.c_str());
        ImGui::Separator();
        ImGui::Text("Total : %.3f ms", ms);
        ImGui::Text("Self  : %.3f ms", selfMs);
        if (parentMs > 0.0f) { ImGui::Text("Parent: %.1f%%", ms / parentMs * 100.0f); }
        if (frameMs > 0.0f) { ImGui::Text("Frame : %.1f%%", ms / frameMs * 100.0f); }
        ImGui::EndTooltip();
    }
}

void PerformanceWindow::DrawPassTree(float frameMs) {
    if (!BeginPassTable("GpuPassTree", "Pass", passRows_.size())) { return; }
    size_t index = 0;
    while (index < passRows_.size()) {
        index = DrawPassTreeRow(index, frameMs);
    }
    ImGui::EndTable();
}

size_t PerformanceWindow::DrawPassTreeRow(size_t index, float frameMs) {
    const PassRow& row = passRows_[index];
    // ごく短い区間は子孫ごと隠す。フレーム全体は常に出す
    if (hideSmallPasses_ && index != 0 && row.scope->ms < kSmallPassMs) {
        return row.subtreeEnd;
    }

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    const bool isLeaf = !row.hasChildren;
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_DrawLinesToNodes;
    if (isLeaf) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Bullet;
    } else if (row.scope->depth < 2) {
        // 上の2段だけ最初から開いておく
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
    }
    const bool open = ImGui::TreeNodeEx(row.scope->name.c_str(), flags);
    PassTooltip(row.path, row.scope->ms, row.selfMs, row.parentMs, frameMs);
    DrawPassColumns(row, frameMs);

    if (isLeaf) { return index + 1; }
    if (!open) { return row.subtreeEnd; }

    // 子を順に描く
    size_t child = index + 1;
    while (child < row.subtreeEnd) {
        child = DrawPassTreeRow(child, frameMs);
    }
    ImGui::TreePop();
    return row.subtreeEnd;
}

void PerformanceWindow::DrawPassRanking(float frameMs) {
    // フレーム全体を除き、自分だけの時間が長い順に並べる
    rankingOrder_.clear();
    for (size_t i = 1; i < passRows_.size(); ++i) {
        if (hideSmallPasses_ && passRows_[i].selfMs < kSmallPassMs) { continue; }
        rankingOrder_.push_back(i);
    }
    std::stable_sort(rankingOrder_.begin(), rankingOrder_.end(), [&](size_t a, size_t b) {
        return passRows_[a].selfMs > passRows_[b].selfMs;
    });

    if (!BeginPassTable("GpuPassRanking", "Pass (by self time)", rankingOrder_.size())) { return; }
    for (size_t i : rankingOrder_) {
        const PassRow& row = passRows_[i];
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::PushID(static_cast<int>(i));
        ImGui::Selectable(row.scope->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
        ImGui::PopID();
        PassTooltip(row.path, row.scope->ms, row.selfMs, row.parentMs, frameMs);
        // 親の名前を薄く添えて、どこの区間か分かるようにする
        if (row.scope->depth > 1) {
            ImGui::SameLine();
            ImGui::TextDisabled("(%s)", row.parentName.c_str());
        }
        DrawPassColumns(row, frameMs);
    }
    ImGui::EndTable();
}
