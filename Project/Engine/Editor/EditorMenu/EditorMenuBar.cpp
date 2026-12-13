#include "pch.h"
#include "Editor/EditorMenu/EditorMenuBar.h"
#include "Graphics/ImGui/ImGuiManager.h"

using namespace GameEngine;

void EditorMenuBar::Run(EditorWindowManager* windowManager) {

	// メインメニュー
	if (ImGui::BeginMainMenuBar()) {

		if (ImGui::BeginMenu("Edit")) {
			ImGui::Text("NoneMaterialEditor");
			ImGui::EndMenu();
		}

		// ウィンドウを表示するかを管理するメニュー
		if (ImGui::BeginMenu("Window")) {
			for (auto& entry : windowManager->GetWindows()) {
				ImGui::MenuItem(entry.window->GetName().c_str(), nullptr, &entry.isOpen);
			}
			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}
}