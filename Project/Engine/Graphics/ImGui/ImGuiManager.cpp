#include "pch.h"
#include "Graphics/ImGui/ImGuiManager.h"
using namespace GameEngine;

void ImGuiManager::Initialize([[maybe_unused]]ID3D12Device* device, [[maybe_unused]] ID3D12GraphicsCommandList* commandList, [[maybe_unused]] const DXGI_SWAP_CHAIN_DESC1& swapChainDesc,
	[[maybe_unused]] WindowsApp* windowsApp, [[maybe_unused]] SrvManager* srvManager) {
#ifdef USE_IMGUI
	commandList_ = commandList;
	windowsApp_ = windowsApp;
	srvManager_ = srvManager;

	// ImGuiの初期化。
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	// グラフ描画用
	ImPlot::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	
	// 使用するフォントを読み込む
	ImFont* baseFont = io.Fonts->AddFontFromFileTTF("Engine/Resources/Text/JetBrainsMono-Regular.ttf", 16.0f);
	if (baseFont == nullptr) {
		assert(false && "Imgui dont load font");
	}

	// フォントをビルド
	io.Fonts->Build();

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

	uint32_t index = srvManager_->AllocateSrvIndex(SrvHeapType::kOther);
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = srvManager_->GetCPUHandle(index);
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = srvManager_->GetGPUHandle(index);

    ApplyStyle();

	ImGui_ImplWin32_Init(windowsApp_->GetHwnd());
	ImGui_ImplDX12_Init(device,
		swapChainDesc.BufferCount,
		rtvDesc.Format,
		srvManager_->GetSRVHeap(),
		cpuHandle,
		gpuHandle);
#endif
}

void ImGuiManager::BeginFrame() {
#ifdef USE_IMGUI
	// ImGuiにフレームが始まる旨を伝える
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGuizmo::BeginFrame();

	//ImGui::Begin("NodeEditor");
	//ImGui::Separator();
	//ed::SetCurrentEditor(g_NodeContext);
	//ed::Begin("My Editor", ImVec2(0.0, 0.0f));
	//int uniqueId = 1;
	//// Start drawing nodes.
	//ed::BeginNode(uniqueId++);
	//ImGui::Text("Node A");
	//ed::BeginPin(uniqueId++, ed::PinKind::Input);
	//ImGui::Text("-> In");
	//ed::EndPin();
	//ImGui::SameLine();
	//ed::BeginPin(uniqueId++, ed::PinKind::Output);
	//ImGui::Text("Out ->");
	//ed::EndPin();
	//ed::EndNode();
	//ed::End();
	//ed::SetCurrentEditor(nullptr);
	//ImGui::End();
#endif
}

void ImGuiManager::EndFrame() {
#ifdef USE_IMGUI
	// ImGuiの内部コマンドを生成する
	ImGui::Render();
#endif
}

void ImGuiManager::Draw() {
#ifdef USE_IMGUI
	// 実際のcommandListのImGuiの描画コマンドを積む
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList_);
#endif
}

void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	// ImGuiの終了処理
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImPlot::DestroyContext();
	ImGui::DestroyContext();
#endif
}

void ImGuiManager::ApplyStyle() {
#ifdef USE_IMGUI
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // レイアウトの調整
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.FramePadding = ImVec2(6, 4);
    style.ItemSpacing = ImVec2(6, 4);
    // 境界線の設定
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.TabBorderSize = 1.0f;

    /// カラーパレット定義
    ImVec4 colorBlack = ImVec4(0.03f, 0.03f, 0.03f, 1.00f);
    ImVec4 colorDarker = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    ImVec4 colorDark = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    // ボタン・フレームの調整
    ImVec4 colorMid = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    ImVec4 colorLight = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
    ImVec4 colorLighter = ImVec4(0.38f, 0.38f, 0.38f, 1.00f);
    // 通常時の境界線
    ImVec4 colorBorder = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    // アクティブ強調カラー
    ImVec4 colorActiveBlue = ImVec4(0.00f, 0.15f, 0.45f, 1.00f);
    ImVec4 colorActiveHover = ImVec4(0.15f, 0.45f, 0.85f, 1.00f);
    ImVec4 colorActiveDark = ImVec4(0.00f, 0.10f, 0.40f, 1.00f);
    // 文字
    ImVec4 colorText = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
    ImVec4 colorTextDisabled = ImVec4(0.45f, 0.45f, 0.45f, 1.00f);

    colors[ImGuiCol_Text] = colorText;
    colors[ImGuiCol_TextDisabled] = colorTextDisabled;
    // ウィンドウ背景
    colors[ImGuiCol_WindowBg] = colorDarker;
    colors[ImGuiCol_ChildBg] = colorDark;
    colors[ImGuiCol_PopupBg] = colorDark;
    // 枠線
    colors[ImGuiCol_Border] = colorBorder;
    colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    // 通常のフレーム背景
    colors[ImGuiCol_FrameBg] = colorBlack;
    colors[ImGuiCol_FrameBgHovered] = colorMid;
    colors[ImGuiCol_FrameBgActive] = colorLight;
    // タイトルバー
    colors[ImGuiCol_TitleBg] = colorBlack;
    colors[ImGuiCol_TitleBgActive] = colorActiveDark;
    colors[ImGuiCol_TitleBgCollapsed] = colorBlack;
    // メニューバー
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);;
    // スクロールバー
    colors[ImGuiCol_ScrollbarBg] = colorBlack;
    colors[ImGuiCol_ScrollbarGrab] = colorMid;
    colors[ImGuiCol_ScrollbarGrabHovered] = colorLight;
    colors[ImGuiCol_ScrollbarGrabActive] = colorActiveBlue;
    // チェックボックスのチェックマーク
    colors[ImGuiCol_CheckMark] = colorActiveBlue;
    // スライダーなどのつまみ
    colors[ImGuiCol_SliderGrab] = colorMid;
    colors[ImGuiCol_SliderGrabActive] = colorActiveBlue;
    // ボタン
    colors[ImGuiCol_Button] = colorMid;
    colors[ImGuiCol_ButtonHovered] = colorLight;
    colors[ImGuiCol_ButtonActive] = colorActiveBlue;
    // ヘッダー
    colors[ImGuiCol_Header] = colorActiveBlue;
    colors[ImGuiCol_HeaderHovered] = colorActiveHover;
    colors[ImGuiCol_HeaderActive] = colorActiveDark;
    // セパレーター
    colors[ImGuiCol_Separator] = colorBorder;
    colors[ImGuiCol_SeparatorHovered] = colorActiveBlue;
    colors[ImGuiCol_SeparatorActive] = colorActiveHover;
    // サイズ変更ハンドル
    colors[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
    colors[ImGuiCol_ResizeGripHovered] = colorLight;
    colors[ImGuiCol_ResizeGripActive] = colorActiveBlue;
    // 選択中のタブ
    colors[ImGuiCol_Tab] = colorDark;
    colors[ImGuiCol_TabHovered] = colorLight;
    colors[ImGuiCol_TabActive] = ImVec4(0.03f, 0.03f, 0.03f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = colorDark;
    colors[ImGuiCol_TabUnfocusedActive] = colorMid;
    // ドッキングのプレビュー
    colors[ImGuiCol_DockingPreview] = ImVec4(0.00f, 0.45f, 0.85f, 0.60f);
    colors[ImGuiCol_DockingEmptyBg] = colorBlack;
    // テーブルの背景
    colors[ImGuiCol_TableHeaderBg] = colorMid;
    colors[ImGuiCol_TableBorderStrong] = colorBorder;
    colors[ImGuiCol_TableBorderLight] = colorBorder;
    colors[ImGuiCol_TableRowBg] = colorDarker;
    colors[ImGuiCol_TableRowBgAlt] = colorDark;
    // テキスト選択時の背景色
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.00f, 0.45f, 0.85f, 0.40f);
    colors[ImGuiCol_DragDropTarget] = colorActiveHover;
    colors[ImGuiCol_NavHighlight] = colorActiveBlue;
#endif
}

namespace GameEngine {

    bool DrawFloat2Control(const char* l, float* v, float w) {
        return DrawVectorControl<float>(l, v, 2, w, 0.01f, 0.0f, 0.0f, "%.3f");
    }
    bool DrawFloat3Control(const char* l, float* v, float w) {
        return DrawVectorControl<float>(l, v, 3, w, 0.01f, 0.0f, 0.0f, "%.3f");
    }
    bool DrawFloat4Control(const char* l, float* v, float w) {
        return DrawVectorControl<float>(l, v, 4, w, 0.01f, 0.0f, 0.0f, "%.3f");
    }
    bool DrawInt2Control(const char* l, int* v, float w) { 
        return DrawVectorControl<int>(l, v, 2, w, 1.0f);
    }
    bool DrawInt3Control(const char* l, int* v, float w) { 
        return DrawVectorControl<int>(l, v, 3, w, 1.0f);
    }
}