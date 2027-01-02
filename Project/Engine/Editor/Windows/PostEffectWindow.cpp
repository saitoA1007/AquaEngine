#include "pch.h"
#include "Editor/Windows/PostEffectWindow.h"
#include "Common/LogManager.h"
#include "Renderer/PostProcess/PostEffectManager.h"
#include "Graphics/Texture/TextureManager.h"
#include "Graphics/RenderPass/RenderPassController.h"
#include "Externals/imgui/implot.h"
// シェーダーと同じ氷の係数と吸収スペクトルの値
#include "Resources/Shaders/IceConstants.hlsli"
#include "Resources/Shaders/RayQuery/RQIceSpectrum.hlsli"

#include <algorithm>
#include <array>
#include <cmath>

using namespace GameEngine;
namespace ned = ax::NodeEditor;

namespace {
    // ============================================================
    // 氷の吸収スペクトルのグラフ
    // ============================================================
    namespace IceSpectrum {
        constexpr int kCount = ICE_SPECTRUM_COUNT;
        constexpr int kSampleCount = ICE_SPECTRAL_SAMPLE_COUNT;
        constexpr float kAbsorption[kCount] = { ICE_ABSORPTION_SPECTRUM_VALUES };
        constexpr float kScale = ICE_ABSORPTION_SPECTRUM_SCALE_VALUE;
        constexpr float kSampleLambda[kSampleCount] = { ICE_SPECTRAL_SAMPLE_LAMBDA_VALUES };
        constexpr float kSampleSigma[kSampleCount] = { ICE_SPECTRAL_SAMPLE_SIGMA_VALUES };
        constexpr float kSampleWeight[kSampleCount * 3] = { ICE_SPECTRAL_SAMPLE_WEIGHT_VALUES };
        constexpr float kLegacy[3] = { ICE_ABSORPTION_RGB_LEGACY_VALUES };

        // グラフに描く厚さの上限
        constexpr float kMaxThickness = 10.0f;
        constexpr int kThicknessPoints = 101;

        // シェーダーのIceSpectralTransmittanceと同じ計算
        std::array<float, 3> Transmittance(float absorpScale, float distance) {
            // 波長ごとの透過率をランベルト・ベールの法則で求め、重みを掛けてRGBに足し合わせる
            std::array<float, 3> t = { 0.0f, 0.0f, 0.0f };
            for (int i = 0; i < kSampleCount; ++i) {
                float e = std::exp(-kSampleSigma[i] * kScale * absorpScale * distance);
                for (int c = 0; c < 3; ++c) { t[c] += kSampleWeight[i * 3 + c] * e; }
            }
            return t;
        }

        // 以前のRGBでの透過率
        std::array<float, 3> LegacyTransmittance(float absorpScale, float distance) {
            // 比較用に、RGBの3色だけで計算する以前の方法の透過率を求める
            std::array<float, 3> t;
            for (int c = 0; c < 3; ++c) { t[c] = std::exp(-kLegacy[c] * absorpScale * distance); }
            return t;
        }

        // リニアの色を表示用(sRGBのガンマ)に直す
        ImVec4 ToDisplay(const std::array<float, 3>& rgb) {
            auto g = [](float v) { return std::pow(std::clamp(v, 0.0f, 1.0f), 1.0f / 2.2f); };
            return ImVec4(g(rgb[0]), g(rgb[1]), g(rgb[2]), 1.0f);
        }

        // サンプルの波長の見た目の色。R,G,Bへの割合を最大1に揃える
        ImU32 SampleColor(int i) {
            // 波長のRGBの重みを、最大の成分が1になるように揃えて表示色にする
            std::array<float, 3> w = { kSampleWeight[i * 3 + 0], kSampleWeight[i * 3 + 1], kSampleWeight[i * 3 + 2] };
            float m = (std::max)({ w[0], w[1], w[2], 1e-6f });
            for (float& v : w) { v /= m; }
            return ImGui::ColorConvertFloat4ToU32(ToDisplay(w));
        }

        // strengthは描画に使っている吸収の強さ
        void Draw(float strength) {
            static float sThickness = 3.0f;
            static float sRoughness = 0.0f;

            ImGui::TextDisabled("Graph preview only: Thickness and Roughness do not change the rendering");
            ImGui::DragFloat("Thickness", &sThickness, 0.1f, 0.0f, kMaxThickness);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Distance travelled inside the ice (world units)");
            }
            ImGui::SliderFloat("Roughness##IceAbsorption", &sRoughness, 0.0f, 1.0f);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Material roughness. Absorption is scaled by 1 - roughness * %.1f", ICE_ROUGHNESS_ABSORPTION_FADE);
            }
            // 粗い表面ほど吸収を弱めた、吸収係数の倍率を求める
            const float absorpScale = (1.0f - sRoughness * ICE_ROUGHNESS_ABSORPTION_FADE) * strength;

            // 透過した白色光の色
            const std::array<float, 3> spectral = Transmittance(absorpScale, sThickness);
            const std::array<float, 3> legacy = LegacyTransmittance(absorpScale, sThickness);
            ImGui::ColorButton("##SpectralColor", ToDisplay(spectral), ImGuiColorEditFlags_NoTooltip, ImVec2(28, 16));
            ImGui::SameLine();
            ImGui::Text("Spectral  R %.3f  G %.3f  B %.3f", spectral[0], spectral[1], spectral[2]);
            ImGui::ColorButton("##LegacyColor", ToDisplay(legacy), ImGuiColorEditFlags_NoTooltip, ImVec2(28, 16));
            ImGui::SameLine();
            ImGui::Text("RGB (old) R %.3f  G %.3f  B %.3f", legacy[0], legacy[1], legacy[2]);

            static ImU32 sSampleColors[kSampleCount];
            for (int i = 0; i < kSampleCount; ++i) { sSampleColors[i] = SampleColor(i); }

            const float plotHeight = 180.0f;

            // 波長ごとの吸収係数
            if (ImPlot::BeginPlot("Absorption coefficient", ImVec2(-1, plotHeight), ImPlotFlags_NoMenus)) {
                ImPlot::SetupAxes("Wavelength (nm)", "sigma (1/unit)", 0, ImPlotAxisFlags_AutoFit);
                ImPlot::SetupAxisLimits(ImAxis_X1, 370.0, 730.0, ImPlotCond_Always);
                ImPlot::SetupLegend(ImPlotLocation_NorthWest);

                float xs[kCount];
                float ys[kCount];
                for (int i = 0; i < kCount; ++i) {
                    xs[i] = ICE_SPECTRUM_LAMBDA_MIN + ICE_SPECTRUM_LAMBDA_STEP * static_cast<float>(i);
                    ys[i] = kAbsorption[i] * kScale * absorpScale;
                }
                ImPlotSpec shade;
                shade.FillColor = ImVec4(0.27f, 0.55f, 0.90f, 1.0f);
                shade.FillAlpha = 0.15f;
                shade.Flags = ImPlotItemFlags_NoLegend;
                ImPlot::PlotShaded("##sigmaFill", xs, ys, kCount, 0.0, shade);

                ImPlotSpec line;
                line.LineColor = ImVec4(0.27f, 0.55f, 0.90f, 1.0f);
                line.LineWeight = 2.0f;
                ImPlot::PlotLine("sigma(lambda)", xs, ys, kCount, line);

                // シェーダーが実際に使う16波長
                float sx[kSampleCount];
                float sy[kSampleCount];
                for (int i = 0; i < kSampleCount; ++i) {
                    sx[i] = kSampleLambda[i];
                    sy[i] = kSampleSigma[i] * kScale * absorpScale;
                }
                ImPlotSpec marker;
                marker.Marker = ImPlotMarker_Circle;
                marker.MarkerSize = 4.0f;
                marker.MarkerFillColors = sSampleColors;
                marker.MarkerLineColor = ImVec4(0.0f, 0.0f, 0.0f, 0.6f);
                ImPlot::PlotScatter("Shader samples", sx, sy, kSampleCount, marker);
                ImPlot::EndPlot();
            }

            // 選んだ厚さを通ったあとの波長ごとの透過率
            if (ImPlot::BeginPlot("Transmittance by wavelength", ImVec2(-1, plotHeight), ImPlotFlags_NoMenus | ImPlotFlags_NoLegend)) {
                ImPlot::SetupAxes("Wavelength (nm)", "Transmittance");
                ImPlot::SetupAxesLimits(370.0, 730.0, 0.0, 1.05, ImPlotCond_Always);

                float xs[kSampleCount];
                float ys[kSampleCount];
                for (int i = 0; i < kSampleCount; ++i) {
                    xs[i] = kSampleLambda[i];
                    ys[i] = std::exp(-kSampleSigma[i] * kScale * absorpScale * sThickness);
                }
                ImPlotSpec bars;
                bars.FillColors = sSampleColors;
                bars.LineColor = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
                ImPlot::PlotBars("##lambdaBars", xs, ys, kSampleCount, 19.0, bars);
                ImPlot::EndPlot();
            }

            // 厚さとRGBチャンネルごとの透過率。縦線をドラッグすると厚さを変えられる
            if (ImPlot::BeginPlot("Transmittance by thickness", ImVec2(-1, plotHeight + 40.0f), ImPlotFlags_NoMenus)) {
                ImPlot::SetupAxes("Thickness (world units)", "Transmittance");
                ImPlot::SetupAxesLimits(0.0, kMaxThickness, 0.0, 1.05, ImPlotCond_Always);
                ImPlot::SetupLegend(ImPlotLocation_NorthEast);

                static float sThicknesses[kThicknessPoints];
                static float sTransmittances[3][kThicknessPoints];
                static float sLegacyTransmittances[3][kThicknessPoints];
                for (int i = 0; i < kThicknessPoints; ++i) {
                    sThicknesses[i] = kMaxThickness * static_cast<float>(i) / static_cast<float>(kThicknessPoints - 1);
                    std::array<float, 3> s = Transmittance(absorpScale, sThicknesses[i]);
                    std::array<float, 3> o = LegacyTransmittance(absorpScale, sThicknesses[i]);
                    for (int c = 0; c < 3; ++c) {
                        sTransmittances[c][i] = s[c];
                        sLegacyTransmittances[c][i] = o[c];
                    }
                }
                const ImVec4 channelColors[3] = {
                    ImVec4(0.89f, 0.29f, 0.28f, 1.0f),
                    ImVec4(0.20f, 0.70f, 0.25f, 1.0f),
                    ImVec4(0.27f, 0.55f, 0.90f, 1.0f),
                };
                const char* spectralNames[3] = { "R spectral", "G spectral", "B spectral" };
                const char* legacyNames[3] = { "R RGB (old)", "G RGB (old)", "B RGB (old)" };
                for (int c = 0; c < 3; ++c) {
                    ImPlotSpec oldLine;
                    oldLine.LineColor = ImVec4(channelColors[c].x, channelColors[c].y, channelColors[c].z, 0.45f);
                    oldLine.LineWeight = 1.0f;
                    ImPlot::PlotLine(legacyNames[c], sThicknesses, sLegacyTransmittances[c], kThicknessPoints, oldLine);

                    ImPlotSpec newLine;
                    newLine.LineColor = channelColors[c];
                    newLine.LineWeight = 2.0f;
                    ImPlot::PlotLine(spectralNames[c], sThicknesses, sTransmittances[c], kThicknessPoints, newLine);
                }

                double dragThickness = sThickness;
                if (ImPlot::DragLineX(0, &dragThickness, ImVec4(1.0f, 1.0f, 1.0f, 0.7f), 1.0f)) {
                    sThickness = static_cast<float>(std::clamp(dragThickness, 0.0, static_cast<double>(kMaxThickness)));
                }
                ImPlot::TagX(sThickness, ImVec4(1.0f, 1.0f, 1.0f, 0.7f), "%.2f", sThickness);
                ImPlot::EndPlot();
            }
        }
    }

    /// <summary>
    /// テクスチャのハンドルを、ImGuiで表示するIDに変換する
    /// </summary>
    /// <param name="tm">テクスチャの管理機能</param>
    /// <param name="handle">テクスチャのハンドル</param>
    static ImTextureID ToImTex(TextureManager* tm, uint32_t handle) {
        D3D12_GPU_DESCRIPTOR_HANDLE h = tm->GetTextureSrvHandlesGPU(handle);
        return (ImTextureID)h.ptr;
    }

    // ヘッダー画像に乗算する色
    static ImU32 HeaderTint(PostEffectNodeKind kind, bool active) {
        if (!active) { return IM_COL32(110, 110, 115, 255); }
        switch (kind) {
        case PostEffectNodeKind::kScene:  return IM_COL32(130, 220, 150, 255);
        case PostEffectNodeKind::kUI:     return IM_COL32(230, 200, 110, 255);
        case PostEffectNodeKind::kOutput: return IM_COL32(248, 140, 120, 255);
        default:                          return IM_COL32(128, 195, 248, 255);
        }
    }

    // ツールバー用のアイコンボタン
    bool IconButton(const char* id, ImTextureID tex, const char* tooltip) {
        const bool pressed = ImGui::ImageButton(id, tex, ImVec2(16, 16));
        if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", tooltip); }
        return pressed;
    }

    // エフェクトノードが有効か
    bool IsNodeOn(const PostEffectNode* n) {
        return n && (n->kind != PostEffectNodeKind::kEffect || n->effect->IsActive());
    }
}

PostEffectWindow::PostEffectWindow(PostEffectManager* postEffectManager, TextureManager* textureManager, RenderPassController* renderPassController) {
    assert(postEffectManager != nullptr);
    assert(textureManager != nullptr);
    assert(renderPassController != nullptr);
    postEffectManager_ = postEffectManager;
    textureManager_ = textureManager;
    renderPassController_ = renderPassController;

    // 画像を取得
    headerBgHandle_ = textureManager_->GetHandleByName("BlueprintBackground.png");
    iconRestoreHandle_ = textureManager_->GetHandleByName("ic_restore_white_24dp.png");
    iconSaveHandle_ = textureManager_->GetHandleByName("saveIcon.png");
    iconLoadHandle_ = textureManager_->GetHandleByName("loadIcon.png");

    ned::Config config;
    // 位置はPostEffectNode::posで管理する
    config.SettingsFile = nullptr;
    context_ = ned::CreateEditor(&config);

    // 見た目の設定は選択中のエディタに適用されるため、一時的に切り替える
    ned::SetCurrentEditor(context_);
    NodeUI::ApplyEditorStyle();
    ned::SetCurrentEditor(nullptr);

    nodeStyle_.width = 240.0f;
    nodeStyle_.iconSize = 24.0f;
    nodeStyle_.headerTexSize = ImVec2(64.0f, 64.0f);
    nodeStyle_.headerTexture = headerBgHandle_ ? ToImTex(textureManager_, headerBgHandle_) : ImTextureID{};
}

PostEffectWindow::~PostEffectWindow() {
    if (context_) { ned::DestroyEditor(context_); }
}

void PostEffectWindow::Draw(bool& isOpen) {
    ImGui::Begin("PostEffect", &isOpen);
    if (!postEffectManager_) { ImGui::TextUnformatted("PostEffectManager is not set."); ImGui::End(); return; }

    PostEffectGraph& graph = postEffectManager_->GetGraph();

    // 前フレームで予約された削除を実行
    ApplyPendingDeletes(graph);

    // ツールバー表示
    DrawToolbar();

    // 左側はインスペクタ
    ImGui::BeginChild("PostEffectInspector", ImVec2(inspectorWidth_, 0), ImGuiChildFlags_Borders);
    DrawInspector(graph);
    ImGui::EndChild();

    // 幅を変えるスプリッター
    ImGui::SameLine();
    ImGui::InvisibleButton("##splitter", ImVec2(4.0f, ImGui::GetContentRegionAvail().y));
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) { ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); }
    if (ImGui::IsItemActive()) {
        inspectorWidth_ = std::clamp(inspectorWidth_ + ImGui::GetIO().MouseDelta.x, 160.0f, 600.0f);
    }
    ImGui::SameLine();

    // 右側はノードエディタ
    ImGui::BeginChild("PostEffectCanvas", ImVec2(0, 0), false,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ned::SetCurrentEditor(context_);
    ned::Begin("PostEffectGraph");

    DrawNodes(graph);
    DrawLinks(graph);
    HandleLinkCreation(graph);
    HandleDeletion(graph);
    UpdateSelection();
    DrawContextMenu();

    ned::End();
    ned::SetCurrentEditor(nullptr);
    ImGui::EndChild();

    ImGui::End();
}

void PostEffectWindow::DrawToolbar() {
    if (IconButton("##reset", ToImTex(textureManager_, iconRestoreHandle_), "Reset")) {
        postEffectManager_->ResetGraph();
        applyPositions_ = true;
        selectedNodeId_ = -1;
    }

    ImGui::SameLine();
    if (ImGui::Button("Fit")) {
        ned::SetCurrentEditor(context_);
        ned::NavigateToContent();
        ned::SetCurrentEditor(nullptr);
    }

    ImGui::SameLine();
    if (IconButton("##save", ToImTex(textureManager_, iconSaveHandle_), "Save")) {
        postEffectManager_->SaveGraph();
    }

    ImGui::SameLine();
    if (IconButton("##load", ToImTex(textureManager_, iconLoadHandle_), "Load")) {
        if (postEffectManager_->LoadGraph()) {
            applyPositions_ = true;
            selectedNodeId_ = -1;
        }
    }

    ImGui::SameLine();
    ImGui::Checkbox("Preview", &showPreview_);
}

void PostEffectWindow::UpdateSelection() {
    ned::NodeId sel[1];
    const int count = ned::GetSelectedNodes(sel, 1);
    selectedNodeId_ = (count > 0) ? static_cast<int>(sel[0].Get()) : -1;
}

void PostEffectWindow::DrawInspector(PostEffectGraph& graph) {
    PostEffectNode* node = (selectedNodeId_ >= 0) ? graph.FindNode(selectedNodeId_) : nullptr;
    if (!node) {
        ImGui::TextDisabled("Not selected");
        return;
    }

    ImGui::Text("%s", node->name.c_str());
    ImGui::Separator();

    if (node->kind == PostEffectNodeKind::kScene) {
        DrawSceneSettings(graph.sceneRtao, graph.sceneTextureLod, graph.sceneCaustic, graph.sceneIceAbsorption);
        return;
    }

    if (node->kind != PostEffectNodeKind::kEffect) {
        ImGui::TextDisabled("No parameter");
        return;
    }

    ImGui::TextDisabled("Type: %s", node->typeName.c_str());

    bool active = node->effect->IsActive();
    if (ImGui::Checkbox("Active", &active)) { node->effect->SetIsActive(active); }

    // 描画結果のパスを残すか。残しておくとプレビューなどから参照できる
    bool keep = !node->passName.empty();
    if (ImGui::Checkbox("Keep pass", &keep)) { postEffectManager_->SetPersistent(node->id, keep); }

    ImGui::Separator();

    ImGui::BeginDisabled(!active);
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
    node->effect->DrawParamUI();
    ImGui::PopItemWidth();
    ImGui::EndDisabled();
}

void PostEffectWindow::DrawSceneSettings(RtaoSettings& rtao, TextureLodSettings& textureLod, CausticSettings& caustic, IceAbsorptionSettings& iceAbsorption) {
    ImGui::TextDisabled("Scene render settings");

    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
    if (ImGui::CollapsingHeader("RTAO", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("RayQuery only");
        ImGui::Checkbox("Enabled", &rtao.enabled);

        ImGui::BeginDisabled(!rtao.enabled);
        int sampleCount = static_cast<int>(rtao.sampleCount);
        if (ImGui::SliderInt("Samples", &sampleCount, 1, 8)) {
            rtao.sampleCount = static_cast<uint32_t>(sampleCount);
        }
        ImGui::SliderFloat("Radius", &rtao.radius, 0.1f, 5.0f);
        ImGui::SliderFloat("Strength", &rtao.strength, 0.0f, 1.0f);
        ImGui::Checkbox("Debug view", &rtao.debugView);

        // 物体が動いたときの残像対策
        ImGui::Checkbox("History clamp", &rtao.historyClamp);
        ImGui::BeginDisabled(!rtao.historyClamp);
        ImGui::SliderFloat("Clamp gamma", &rtao.clampGamma, 0.5f, 4.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Smaller: less ghosting, more noise");
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled();

        // 環境光はAOが無効でも使われる
        ImGui::SliderFloat("Ambient", &rtao.ambientIntensity, 0.0f, 2.0f);

        if (ImGui::Button("Reset RTAO")) { rtao = RtaoSettings{}; }
    }

    // レイトレーシングでのテクスチャのミップレベル
    if (ImGui::CollapsingHeader("Texture LOD", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("RayQuery only");
        ImGui::Checkbox("Enabled##TexLod", &textureLod.enabled);
        ImGui::BeginDisabled(!textureLod.enabled);
        ImGui::SliderFloat("Bias", &textureLod.bias, -2.0f, 2.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Positive: blurrier / Negative: sharper");
        }
        ImGui::EndDisabled();
        if (ImGui::Button("Reset Texture LOD")) { textureLod = TextureLodSettings{}; }
    }

    // フォトンによる氷のコースティクス
    if (ImGui::CollapsingHeader("Caustics", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("RayQuery only");
        ImGui::Checkbox("Enabled##Caustic", &caustic.enabled);

        ImGui::BeginDisabled(!caustic.enabled);
        int photonResolution = static_cast<int>(caustic.photonResolution);
        if (ImGui::SliderInt("Photons", &photonResolution, 128, static_cast<int>(CausticSettings::kMaxPhotonResolution))) {
            caustic.photonResolution = static_cast<uint32_t>(photonResolution);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Photons per side shot over the ice (N x N)");
        }
        ImGui::SliderFloat("Emit range", &caustic.emitRange, 1.0f, 128.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Ice within this radius around the camera casts caustics");
        }
        int gatherRadius = static_cast<int>(caustic.gatherRadius);
        if (ImGui::SliderInt("Gather radius", &gatherRadius, 1, static_cast<int>(CausticSettings::kMaxGatherRadius))) {
            caustic.gatherRadius = static_cast<uint32_t>(gatherRadius);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Larger: smoother but blurrier (pixels)");
        }
        ImGui::SliderFloat("Intensity##Caustic", &caustic.intensity, 0.0f, 4.0f);
        ImGui::SliderFloat("Ice shadow", &caustic.iceShadowDensity, 0.0f, 1.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Shadow density of ice. The transmitted light is carried by photons");
        }
        ImGui::Checkbox("Spectral", &caustic.spectral);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Each photon carries a wavelength and refracts by its own IOR");
        }
        // 波長ごとに屈折を変える場合だけ、分散の強さを編集できるようにする
        ImGui::BeginDisabled(!caustic.spectral);
        ImGui::SliderFloat("Dispersion", &caustic.dispersion, 0.0f, 30.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Scale of IOR change by wavelength. 1 = real ice");
        }
        ImGui::EndDisabled();
        ImGui::Checkbox("Debug view##Caustic", &caustic.debugView);
        ImGui::EndDisabled();

        if (ImGui::Button("Reset Caustics")) { caustic = CausticSettings{}; }
    }
    if (ImGui::CollapsingHeader("Ice absorption")) {
        ImGui::TextDisabled("Spectral Beer-Lambert used by RayQuery ice");
        ImGui::SliderFloat("Strength##IceAbsorption", &iceAbsorption.strength, 0.0f, 5.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Scale of the absorption coefficient. Affects ice and caustics. 0 = clear, 1 = default");
        }
        if (ImGui::Button("Reset Ice absorption")) { iceAbsorption = IceAbsorptionSettings{}; }
        ImGui::Separator();
        // グラフは横幅いっぱいに描く
        ImGui::PopItemWidth();
        IceSpectrum::Draw((std::max)(iceAbsorption.strength, 0.0f));
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
    }
    ImGui::PopItemWidth();
}

void PostEffectWindow::DrawNodes(PostEffectGraph& graph) {
    for (auto& node : graph.nodes) {
        // 初回とリセット後は保存位置をエディタへ、それ以外はエディタの位置を保存側へ
        if (applyPositions_) { ned::SetNodePosition(node->id, ImVec2(node->pos.x, node->pos.y)); }

        DrawNode(graph, *node);

        // ユーザーがノードを動かした場合に備えて、現在の位置を保存
        if (!applyPositions_) {
            const ImVec2 p = ned::GetNodePosition(node->id);
            node->pos = { p.x, p.y };
        }
    }
    applyPositions_ = false;
}

void PostEffectWindow::DrawNode(PostEffectGraph& graph, PostEffectNode& node) {
    
    const bool isEffect = node.kind == PostEffectNodeKind::kEffect;
    const bool active = !isEffect || node.effect->IsActive();
    const Pin* mainIn = node.inputs.empty() ? nullptr : &node.inputs[0];
    const bool hasOut = node.kind != PostEffectNodeKind::kOutput;
    const ImU32 flowColor = IM_COL32_WHITE;

    NodeUI::NodeBuilder nb(nodeStyle_);
    nb.Begin(node.id);

    // ヘッダー
    nb.BeginHeader(node.label, HeaderTint(node.kind, active));
    if (isEffect) {
        ImGui::SameLine(0, 16);
        bool a = node.effect->IsActive();
        if (ImGui::Checkbox("##active", &a)) { node.effect->SetIsActive(a); }
    }
    nb.EndHeader();

    // メインの入出力
    if (mainIn && hasOut) {
        nb.PinPair(ned::PinId(mainIn->id), "", NodeUI::PinIconType::kFlow, flowColor, graph.IsPinLinked(mainIn->id),
            ned::PinId(node.output.id), "", NodeUI::PinIconType::kFlow, flowColor, graph.IsPinLinked(node.output.id));
    } else if (mainIn) {
        nb.InputPin(ned::PinId(mainIn->id), "", NodeUI::PinIconType::kFlow, flowColor, graph.IsPinLinked(mainIn->id));
    } else if (hasOut) {
        nb.OutputPin(ned::PinId(node.output.id), "", NodeUI::PinIconType::kFlow, flowColor, graph.IsPinLinked(node.output.id));
    }

    // 2番目以降の入力
    for (size_t i = 1; i < node.inputs.size(); ++i) {
        const Pin& pin = node.inputs[i];
        nb.InputPin(ned::PinId(pin.id), pin.name, NodeUI::PinIconType::kData, NodeUI::PinTypeColor(pin.pinType), graph.IsPinLinked(pin.id));
    }

    // Sceneノードはシーン描画の設定
    if (node.kind == PostEffectNodeKind::kScene) {
        nb.BeginContent();
        ImGui::Checkbox("RTAO", &graph.sceneRtao.enabled);
        ImGui::Checkbox("Caustics", &graph.sceneCaustic.enabled);
    }

    // パラメータ
    if (isEffect) {
        nb.BeginContent();

        // 保存パスに記入するか
        bool keep = !node.passName.empty();
        if (ImGui::Checkbox("Keep pass", &keep)) {
            postEffectManager_->SetPersistent(node.id, keep);
        }
    }

    // 中間描画結果のプレビュー
    if (showPreview_) {
        ImTextureID tex{};
        const std::string pass = GetPreviewPassName(node);
        if (!pass.empty()) { tex = (ImTextureID)renderPassController_->GetSrvHandle(pass).ptr; }
        nb.Preview(tex, !active);
    }

    nb.End();
}

void PostEffectWindow::DrawLinks(const PostEffectGraph& graph) {
    // Outputに到達する経路上のノードを集める
    std::unordered_set<int> livePath;
    std::vector<int> order;
    if (graph.BuildOrder(order)) { livePath.insert(order.begin(), order.end()); }

    for (const Link& link : graph.links) {
        const Pin* s = graph.FindPin(link.startPinId);
        const Pin* e = graph.FindPin(link.endPinId);

        // 両端のノードが経路上にあり、有効なエフェクトなら流す
        const bool flowing = s && e
            && livePath.contains(s->parentNodeId) && livePath.contains(e->parentNodeId)
            && IsNodeOn(graph.FindNode(s->parentNodeId)) && IsNodeOn(graph.FindNode(e->parentNodeId)) 
            && !IsDeletePending(graph, link);

        const ImColor color = flowing ? ImColor(120, 200, 255, 230) : ImColor(110, 110, 120, 160);
        ned::Link(link.id, link.startPinId, link.endPinId, color, flowing ? 2.5f : 1.5f);

        if (flowing) { ned::Flow(link.id, ned::FlowDirection::Forward); }
    }
}

void PostEffectWindow::HandleLinkCreation(PostEffectGraph& graph) {
    if (ned::BeginCreate()) {
        ned::PinId a, b;
        if (ned::QueryNewLink(&a, &b) && a && b) {
            int startId = static_cast<int>(a.Get());
            int endId = static_cast<int>(b.Get());

            // 入力→出力の順でドラッグされた場合は入れ替えて正規化する
            const Pin* pa = graph.FindPin(startId);
            if (pa && pa->pinKind == PinKind::kInput) { std::swap(startId, endId); }

            if (graph.CanConnect(startId, endId)) {
                if (ned::AcceptNewItem()) { graph.AddLink(startId, endId); }
            } else {
                ned::RejectNewItem(ImColor(255, 80, 80), 2.0f);   // 繋げない場合は赤
            }
        }
    }
    ned::EndCreate();
}

void PostEffectWindow::HandleDeletion(PostEffectGraph& graph) {
    // 描画中に消すとノードの配列が変わってしまうため、予約だけして次のフレームで削除する
    if (ned::BeginDelete()) {
        ned::LinkId linkId;
        while (ned::QueryDeletedLink(&linkId)) {
            pendingLinkDeletes_.push_back(static_cast<int>(linkId.Get()));
            ned::RejectDeletedItem();
        }

        ned::NodeId nodeId;
        while (ned::QueryDeletedNode(&nodeId)) {
            const PostEffectNode* n = graph.FindNode(static_cast<int>(nodeId.Get()));
            // Scene、Outputは消せない
            if (n && n->kind == PostEffectNodeKind::kEffect) {
                pendingNodeDeletes_.push_back(n->id);
            }
            ned::RejectDeletedItem();
        }
    }
    ned::EndDelete();
}

void PostEffectWindow::DrawContextMenu() {
    // 中断すると座標系が変わるため、先にマウスの位置を取得しておく
    const ImVec2 openPos = ImGui::GetMousePos();
    ned::Suspend();

    if (ned::ShowBackgroundContextMenu()) {
        popupCanvasPos_ = ned::ScreenToCanvas(openPos);
        ImGui::OpenPopup("AddPostEffectNode");
    }

    if (ImGui::BeginPopup("AddPostEffectNode")) {
        ImGui::TextUnformatted("Add Effect");
        ImGui::Separator();

        const std::vector<std::string> types = postEffectManager_->GetEffectTypeNames();
        for (const std::string& type : types) {
            if (!ImGui::MenuItem(type.c_str())) { continue; }
            if (PostEffectNode* added = postEffectManager_->CreateEffectNode(type)) {
                added->pos = { popupCanvasPos_.x, popupCanvasPos_.y };
                ned::SetNodePosition(added->id, popupCanvasPos_);
            }
        }
        if (types.empty()) { ImGui::TextDisabled("(no effect types)"); }
        ImGui::EndPopup();
    }

    ned::Resume();
}

void PostEffectWindow::ApplyPendingDeletes(PostEffectGraph& graph) {
    if (pendingNodeDeletes_.empty() && pendingLinkDeletes_.empty()) { return; }

    // 消えるノードが選択されたままにならないようにする
    ned::SetCurrentEditor(context_);
    ned::ClearSelection();
    ned::SetCurrentEditor(nullptr);
    selectedNodeId_ = -1;

    for (int id : pendingNodeDeletes_) { postEffectManager_->DestroyEffectNode(id); }
    for (int id : pendingLinkDeletes_) { graph.RemoveLink(id); }
    pendingNodeDeletes_.clear();
    pendingLinkDeletes_.clear();
}

bool PostEffectWindow::IsDeletePending(const PostEffectGraph& graph, const Link& link) const {
    auto has = [](const std::vector<int>& v, int id) {
        return std::find(v.begin(), v.end(), id) != v.end();
        };
    if (has(pendingLinkDeletes_, link.id)) { return true; }

    // 削除予約のノードにつながるリンクも対象
    const Pin* s = graph.FindPin(link.startPinId);
    const Pin* e = graph.FindPin(link.endPinId);
    return (s && has(pendingNodeDeletes_, s->parentNodeId))
        || (e && has(pendingNodeDeletes_, e->parentNodeId));
}

std::string PostEffectWindow::GetPreviewPassName(const PostEffectNode& node) const {
    switch (node.kind) {
        // 元のシーン画像
    case PostEffectNodeKind::kScene:
        return renderPassController_->GetSceneFinalPass();

        // UIだけを描いた画像
    case PostEffectNodeKind::kUI:
        return renderPassController_->GetUIPass();

        // 各エフェクトのパス
    case PostEffectNodeKind::kEffect:
        return node.passName;    

    case PostEffectNodeKind::kOutput: {
        return postEffectManager_->GetFinalPassName();
    }
    }
    return {};
}