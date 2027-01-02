#pragma once
#include "System/Base/EngineSubsystemBase.h"

#include "Graphics/ImGui/ImGuiManager.h"

#include "Graphics/DirectX/GraphicsDevice.h"
#include "Graphics/PSO/DXC.h"
#include "Renderer/RenderPipeline.h"
#include "Renderer/Queue/RenderQueue.h"
#include "Graphics/Debug/DebugRenderer.h"
#include "Graphics/RenderPass/RenderTextureManager.h"
#include "Graphics/Buffers/BufferRefManager.h"
#include "Renderer/SceneRenderManager.h"

// あとで削除するべき処理
#include "Graphics/PSO/CopyPSO.h"
#include "Graphics/Raytracing/RaytracingPipeline.h"
#include "Graphics/Raytracing/RayQueryPipeline.h"

namespace GameEngine {

    /// <summary>
    /// 描画機能
    /// </summary>
    class GraphicsSubsystem : public EngineSubsystemBase {
    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        GraphicsSubsystem();

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~GraphicsSubsystem();

        /// <summary>
        /// DirectXと描画に使う機能を作成する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// GPUの完了を待ってから、描画機能を終了する
        /// </summary>
        void Finalize()   override;


        /// フレーム制御
        void BeginFrame();
        void EndFrame();

    public:

        /// アクセサ
        GraphicsDevice* GetGraphicsDevice() const { return graphicsDevice_.get(); }

        /// <summary>
        /// シェーダーのコンパイル機能を取得
        /// </summary>
        DXC* GetDXC() const { return dxc_.get(); }

        /// <summary>
        /// PSO管理を取得
        /// </summary>
        PSOManager* GetPSOManager() const { return psoManager_.get(); }

        /// <summary>
        /// レンダリングパイプラインを取得
        /// </summary>
        RenderPipeline* GetRenderPipeline() const { return renderPipeline_.get(); }

        /// <summary>
        /// レンダーパス管理を取得
        /// </summary>
        RenderPassController* GetRenderPassCtrl() const { return renderPassController_.get(); }

        /// <summary>
        /// 描画の登録先を取得
        /// </summary>
        RenderQueue* GetRenderQueue() const { return renderQueue_.get(); }

        /// <summary>
        /// デバック描画を取得
        /// </summary>
        DebugRenderer* GetDebugRenderer() const { return debugRenderer_.get(); }

        /// <summary>
        /// ImGui管理を取得
        /// </summary>
        ImGuiManager* GetImGuiManager() const { return imGuiManager_.get(); }

        /// <summary>
        /// ポストエフェクト管理を取得
        /// </summary>
        PostEffectManager* GetPostEffectManager() const { return postEffectManager_.get(); }

        /// <summary>
        /// DXRのレイトレーシングのパイプラインを取得
        /// </summary>
        RaytracingPipeline* GetRaytracingPipeline() const { return raytracingPipeline_.get(); }

        /// <summary>
        /// RayQueryのレイトレーシングのパイプラインを取得
        /// </summary>
        RayQueryPipeline* GetRayQueryPipeline() const { return rayQueryPipeline_.get(); }

    private:
        // imGui機能
        std::unique_ptr<ImGuiManager> imGuiManager_;

        // DirectXのコア機能
        std::unique_ptr<GraphicsDevice> graphicsDevice_;
        std::unique_ptr<DXC> dxc_;
        // 描画の流れを管理
        std::unique_ptr<RenderPipeline> renderPipeline_;
        // 描画処理
        std::unique_ptr<RenderQueue> renderQueue_;
        // シーンの描画管理機能
        std::unique_ptr<SceneRenderManager> sceneRenderManager_;
        // ポストエフェクト
        std::unique_ptr<PostEffectManager> postEffectManager_;
        // デバック描画機能
        std::unique_ptr<DebugRenderer> debugRenderer_;
        // レンダーテクスチャの管理機能
        std::unique_ptr<RenderTextureManager> renderTextureManager_;
        // レンダーパスの管理機能
        std::unique_ptr<RenderPassController> renderPassController_;
        // pso管理機能
        std::unique_ptr<PSOManager> psoManager_;
        // レイトレーシングの描画環境構築機能
        std::unique_ptr<RaytracingPipeline> raytracingPipeline_;
        // RayQueryによるレイトレーシングの描画環境
        std::unique_ptr<RayQueryPipeline> rayQueryPipeline_;

        // バッファのアクセスデータ管理機能
        std::unique_ptr<BufferRefManager> bufferRefManager_;

        std::unique_ptr<CopyPSO> copyPSO_;

    private:
        /// <summary>
        /// 画面へのコピーに使うPSOを作成する
        /// </summary>
        void InitializePSO();
    };
}