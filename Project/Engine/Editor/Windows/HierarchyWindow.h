#pragma once
#include "Editor/Windows/IEditorWindow.h"
#include "Graphics/ImGui/ImGuiManager.h"

namespace GameEngine {

    // 前方宣言
    class GameParamEditor;

    /// <summary>
    /// 登録されているパラメータのグループを一覧表示するエディタウィンドウ
    /// </summary>
    class HierarchyWindow : public IEditorWindow {
    public:
        /// <summary>
        /// パラメータ管理を受け取る
        /// </summary>
        /// <param name="gameParamEditor">パラメータの管理機能</param>
        HierarchyWindow(GameParamEditor* gameParamEditor);

        /// <summary>
        /// パラメータのグループ一覧のウィンドウを描画する
        /// </summary>
        /// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
        void Draw(bool& isOpen) override;

        /// <summary>
        /// ウィンドウ名を取得する
        /// </summary>
        std::string GetName() const override { return "ParameterHierarchy"; }

    private:
        GameParamEditor* gameParamEditor_ = nullptr;
    };
}
