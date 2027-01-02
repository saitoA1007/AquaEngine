#pragma once
#include "System/Base/EngineSubsystemBase.h"

#include "Scene/SceneManager.h"
#include "Scene/SceneRegistry.h"
#include "Scene/SceneChangeRequest.h"
#include "Objects/GameObjectManager.h"
#include "Collision/CollisionManager.h"
#include "Objects/StaticGameObjectManager.h"

namespace GameEngine {

    /// <summary>
    /// シーンサブシステム
    /// シーン遷移・ゲームオブジェクト・当たり判定を統括する
    /// </summary>
    class SceneSubsystem : public EngineSubsystemBase {
    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        SceneSubsystem();

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~SceneSubsystem();

        /// <summary>
        /// 当たり判定、オブジェクト、シーンの管理機能を作成する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// シーンを破棄する
        /// </summary>
        void Finalize() override;


        /// ゲームプレイ更新
        void UpdateGameplay();

        /// デバック専用更新
        void UpdateDebug();

        /// 描画コマンドを積む
        void Draw();

        /// シーンをリセット
        void ResetCurrentScene();

        /// シーンを切り替える
        void ChangeScene(const std::string& sceneName);

        // シーンを初期化
        void SceneInitialize();

        /// <summary>
        /// 現在のシーン名を取得
        /// </summary>
        std::string GetCurrentSceneName() const;

        /// <summary>
        /// シーン管理を取得
        /// </summary>
        SceneManager* GetSceneManager() const { return sceneManager_.get(); }

        /// <summary>
        /// シーンの登録先を取得
        /// </summary>
        SceneRegistry* GetSceneRegistry() const { return sceneRegistry_.get(); }

        /// <summary>
        /// シーン切り替えのリクエスト先を取得
        /// </summary>
        SceneChangeRequest* GetSceneChangeRequest() const { return sceneChangeRequest_.get(); }

        /// <summary>
        /// ゲームオブジェクト管理を取得
        /// </summary>
        GameObjectManager* GetGameObjectManager() const { return gameObjectManager_.get(); }

        /// <summary>
        /// 当たり判定管理を取得
        /// </summary>
        CollisionManager* GetCollisionManager() const { return collisionManager_.get(); }

        /// <summary>
        /// 静的オブジェクト管理を取得
        /// </summary>
        StaticGameObjectManager* GetStaticObjectManager() const { return staticObjectManager_.get(); }

    private:
 
        std::unique_ptr<SceneManager> sceneManager_;
        std::unique_ptr<SceneRegistry> sceneRegistry_;
        std::unique_ptr<SceneChangeRequest> sceneChangeRequest_;

        // ゲームオブジェクト管理
        std::unique_ptr<GameObjectManager> gameObjectManager_;

        // 当たり判定管理
        std::unique_ptr<CollisionManager> collisionManager_;

        // 配置する用のオブジェクト管理
        std::unique_ptr<StaticGameObjectManager> staticObjectManager_;
    };
}