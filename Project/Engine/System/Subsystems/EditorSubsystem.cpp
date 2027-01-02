#include "pch.h"
#ifdef USE_IMGUI
#include "System/Subsystems/EditorSubsystem.h"
#include "System/Subsystems/ResourceSubsystem.h"
#include "System/Subsystems/GraphicsSubsystem.h"
#include "System/Subsystems/SceneSubsystem.h"
#include "System/Subsystems/InputSubsystem.h"
#include "System/Subsystems/ResourceSubsystem.h"

// デバック機能
#include "Editor/EditorMenu/EditorWindowManager.h"
#include "Editor/EditorMenu/EditorMenuBar.h"
#include "Editor/EditorMenu/EditorLayout.h"
#include "Editor/EditorMenu/EditorToolBar.h"
#include "Editor/EditorMenu/SceneMenuBar.h"
#include "Editor/EditorMenu/ViewOptionsBar.h"
#include "Editor/EditorMenu/AddObjectBar.h"

// デバックウィンドウ
#include "Editor/Windows/SceneWindow.h"
#include "Editor/Windows/AssetWindow.h"
#include "Editor/Windows/ConsoleWindow.h"
#include "Editor/Windows/HierarchyWindow.h"
#include "Editor/Windows/InspectorWindow.h"
#include "Editor/Windows/PerformanceWindow.h"
#include "Editor/Windows/MaterialNodeWindow.h"
#include "Editor/Windows/PixWindow.h"
#include "Editor/Windows/EffectEditorWindow.h"
#include "Editor/Windows/PostEffectWindow.h"

using namespace GameEngine;

EditorSubsystem::EditorSubsystem() = default;
EditorSubsystem::~EditorSubsystem() = default;

void EditorSubsystem::Initialize() {
    auto* graphics = GetContext().graphics;
    auto* resource = GetContext().resource;
    auto* scene = GetContext().scene;

    auto gridModel = resource->GetModelManager()->GetNameByModel("Grid");

    // エディタ機能
    windowManager_ = std::make_unique<EditorWindowManager>();
    menuBar_ = std::make_unique<EditorMenuBar>();
    editorLayout_ = std::make_unique<EditorLayout>();
    editorToolBar_ = std::make_unique<EditorToolBar>(resource->GetTextureManager());
    sceneMenuBar_ = std::make_unique<SceneMenuBar>(scene->GetSceneChangeRequest());
    viewOptionsBar_ = std::make_unique<ViewOptionsBar>(GetContext().input->GetInput(), graphics->GetRenderQueue(), graphics->GetDebugRenderer(), gridModel);
    addObjectBar_ = std::make_unique<AddObjectBar>(scene->GetStaticObjectManager(),
        graphics->GetRenderQueue(), viewOptionsBar_->GetDebugCamera(), resource->GetGameParamEditor());

    // ウィンドウの内容を登録する
    windowManager_->RegisterWindow(std::make_unique<SceneWindow>(graphics->GetRenderPassCtrl(), addObjectBar_.get(), viewOptionsBar_->GetDebugCamera()));
    windowManager_->RegisterWindow(std::make_unique<AssetWindow>(resource->GetTextureManager()));
    windowManager_->RegisterWindow(std::make_unique<HierarchyWindow>(resource->GetGameParamEditor()));
    windowManager_->RegisterWindow(std::make_unique<InspectorWindow>(resource->GetGameParamEditor(), resource->GetTextureManager()));
    windowManager_->RegisterWindow(std::make_unique<ConsoleWindow>());
    windowManager_->RegisterWindow(std::make_unique<PerformanceWindow>());
    windowManager_->RegisterWindow(std::make_unique<MaterialNodeWindow>(graphics->GetPSOManager(), resource->GetTextureManager()));
    windowManager_->RegisterWindow(std::make_unique<PixWindow>());
    windowManager_->RegisterWindow(std::make_unique<EffectEditorWindow>(resource->GetTextureManager(), 
        resource->GetModelManager(), resource->GetGameParamEditor(), resource->GetEffectsManager()));
    windowManager_->RegisterWindow(std::make_unique<PostEffectWindow>(graphics->GetPostEffectManager(), resource->GetTextureManager(), graphics->GetRenderPassCtrl()));

    // レイアウトのデータを取得する
    editorLayout_->LoadLayout(windowManager_->GetWindows());  
}

void EditorSubsystem::Update() {
    BeginDockSpace();

    sceneMenuBar_->Run();
    viewOptionsBar_->Run();
    addObjectBar_->Run();
    menuBar_->Run(windowManager_.get());
    editorToolBar_->Run();
    windowManager_->DrawAllWindows();
}

void EditorSubsystem::Finalize() {
    // レイアウトデータを保存する
    editorLayout_->SaveLayout(windowManager_->GetWindows());
}

void EditorSubsystem::SceneReset() {
    addObjectBar_->Clear();
}

bool EditorSubsystem::IsActiveUpdate() const {
    return editorToolBar_->GetIsActiveUpdate();
}

bool EditorSubsystem::IsPause() const {
    return editorToolBar_->GetIsPauce();
}

void EditorSubsystem::BeginDockSpace() {
    // メインウィンドウの全体を覆う、枠の無いウィンドウの設定
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDocking;
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    windowFlags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImGui::Begin("DockSpace Window", nullptr, windowFlags);
    ImGui::PopStyleVar(2);
    ImGuiID dockspaceId = ImGui::GetID("MainDockSpace");
    ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    ImGui::End();
}
#endif