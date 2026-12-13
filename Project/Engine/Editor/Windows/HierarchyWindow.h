#pragma once
#include "Editor/Windows/IEditorWindow.h"
#include "Graphics/ImGui/ImGuiManager.h"

namespace GameEngine {

    // 前方宣言
    class GameParamEditor;

    class HierarchyWindow : public IEditorWindow {
    public:
        HierarchyWindow(GameParamEditor* gameParamEditor);

        void Draw(bool& isOpen) override;
        std::string GetName() const override { return "ParameterHierarchy"; }

    private:
        GameParamEditor* gameParamEditor_ = nullptr;
    };
}
