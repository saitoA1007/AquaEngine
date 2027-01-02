#pragma once
#ifdef USE_IMGUI
#include "System/Base/EngineSubsystemBase.h"

namespace GameEngine {

    // エディター機能の前方宣言
    class EditorWindowManager;
    class EditorMenuBar;
    class SceneMenuBar;
    class EditorLayout;
    class EditorToolBar;
    class ViewOptionsBar;
    class AddObjectBar;
    class GameParamEditor;

    /// <summary>
    /// エディタシステム
    /// </summary>
    class EditorSubsystem : public EngineSubsystemBase {
    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        EditorSubsystem();

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~EditorSubsystem();

        /// <summary>
        /// エディタのメニューとウィンドウを作成する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// エディタのメニューとウィンドウを描画する
        /// </summary>
        void Update()     override;

        /// <summary>
        /// ウィンドウの表示状態を保存する
        /// </summary>
        void Finalize()   override;


        /// <summary>
        /// ゲームの更新を実行する状態か
        /// </summary>
        /// <returns>更新を実行する状態ならtrue</returns>
        bool IsActiveUpdate() const;

        /// <summary>
        /// 一時停止中か
        /// </summary>
        /// <returns>一時停止中ならtrue</returns>
        bool IsPause() const;

        /// <summary>
        /// シーンの切り替え時に、操作の履歴をリセットする
        /// </summary>
        void SceneReset();

    private:
        // 各ウィンドウ
        std::unique_ptr<EditorWindowManager> windowManager_;

        // メニューバー
        std::unique_ptr<EditorMenuBar> menuBar_;

        // シーンの管理機能
        std::unique_ptr<SceneMenuBar> sceneMenuBar_;

        // エディターの表示管理
        std::unique_ptr<EditorLayout> editorLayout_;

        // シーンの操作などをおこなう
        std::unique_ptr<EditorToolBar> editorToolBar_;

        // ビュー
        std::unique_ptr<ViewOptionsBar> viewOptionsBar_;

        // オブジェクトの配置をおこなう
        std::unique_ptr<AddObjectBar> addObjectBar_;

    private:

        /// <summary>
        /// Dockをするためのスペースを作成する
        /// </summary>
        void BeginDockSpace();
    };
} 
#endif