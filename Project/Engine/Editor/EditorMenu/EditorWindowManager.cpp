#include "pch.h"
#include"Editor/EditorMenu/EditorWindowManager.h"
#include"Graphics/ImGui/ImGuiManager.h"

using namespace GameEngine;

void EditorWindowManager::RegisterWindow(std::unique_ptr<IEditorWindow> window) {
	windows_.push_back({ std::move(window), true });
}

void EditorWindowManager::DrawAllWindows() {
    for (auto& entry : windows_) {
        if (entry.isOpen)
            entry.window->Draw(entry.isOpen);
    }
}