#pragma once
#include <vector>
#include <map>
#include <unordered_map>

#include "Renderer/Queue/DrawRequest.h"
#include "Graphics/RenderPass/RenderPassController.h"

#include "Graphics/Buffers/RefBuffer.h"
#include "3D/Camera/Camera.h"
#include "3D/Light/LightManager.h"
#include "3D/Light/DirectionalLight.h"
#include "Graphics/Raytracing/TLAS.h"

#include "Graphics/PSO/BlendMode.h"

namespace GameEngine {

    class FractureStaticMesh;
    class MeltingIceMesh;

    /// <summary>
    /// 溜めた描画コマンドを解放する機能
    /// </summary>
    class RenderQueue {
    public:
        /// <summary>
        /// WBOIT(順序に依存しない半透明描画)の重み計算の設定値
        /// </summary>
        struct WBOITData {
            float nearPlane; // ニアプレーン距離
            float farPlane; // ファープレーン距離
            float alphaThreshold; // 棄却アルファ閾値
            float depthPow; // 深度感度指数

            float weightMin; // 重みの下限
            float weightMax; // 重みの上限
            float pad[2];
        };

        /// <summary>
        /// GPUパーティクルの描画に使用するカメラの行列
        /// </summary>
        struct PerView
        {
            Matrix4x4 viewProjection;
            Matrix4x4 billboardMatrix;
        };

    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        RenderQueue();

        ~RenderQueue() = default;

        // 初期化処理
        void Initialize();

        /// <summary>
        /// 使用するカメラのデータとライトを更新する
        /// </summary>
        void Update();
     
    public:

        /// <summary>
        /// 描画に使うカメラを設定する
        /// </summary>
        /// <param name="camera">使用するカメラ</param>
        void SetCamera(Camera* camera) {
            cameraPtr_ = camera;
        }

        // デバックカメラのデータを設定する。描画時にフレーム用の領域へ書き込んで使う
        void SetDebugCamera(const CameraForGPU* cameraData) {
            debugCameraData_ = cameraData;
        }

        /// <summary>
        /// デバックカメラを使うかを設定
        /// </summary>
        /// <param name="useDebugCamera">デバックカメラを使うか</param>
        /// <param name="vpMatrix4x4">デバックカメラのビュープロジェクション行列</param>
        /// <param name="worldMatrix">デバックカメラのワールド行列</param>
        void SetUseDebugCamera(const bool& useDebugCamera,const Matrix4x4& vpMatrix4x4, const Matrix4x4& worldMatrix) {
            useDebugCamera_ = useDebugCamera;

            if (useDebugCamera_) {
                auto* perViewData = perViewData_.GetData();
                perViewData->viewProjection = vpMatrix4x4;

                // ビルボードの回転行列を作成
                //Matrix4x4 backToFrontMatrix = Math::MakeRotateYMatrix(0.0f);
                //Matrix4x4 billboardMatrix = backToFrontMatrix * worldMatrix;
                //billboardMatrix.m[3][0] = 0.0f;
                //billboardMatrix.m[3][1] = 0.0f;
                //billboardMatrix.m[3][2] = 0.0f;

                perViewData->billboardMatrix = worldMatrix;
            }
        }

        // デバックカメラのワールド行列を取得
        Matrix4x4 GetDebugCameraWorldMatrix() const {
            auto* perViewData = perViewData_.GetData();
            return perViewData->billboardMatrix;
        }

        /// <summary>
        /// デバックカメラを使うかを取得
        /// </summary>
        /// <returns>デバックカメラを使う場合はtrue</returns>
        const bool& GetUseDebugCamera() const { return useDebugCamera_; }

        // レイトレーシングをRayQueryで行うか
        void SetUseRayQuery(bool useRayQuery) { useRayQuery_ = useRayQuery; }
        bool GetUseRayQuery() const { return useRayQuery_; }

        // カメラのデータを取得
        const CameraForGPU& GetCameraData() const { return mainCamera_.GetGpuData(); }

        // カメラを取得
        Camera& GetMainCamera() { return mainCamera_; }

        // デバックカメラのデータを取得
        const CameraForGPU* GetDebugCameraData() const { return debugCameraData_; }

        // ライトリソースを取得
        GpuResource* GetLightResource() { return lightManager_.GetConstantBuffer(); }

        // ライト管理機能を取得
        LightManager* GetLightManager() { return &lightManager_; }

        // wboitリソースを取得
        GpuResource* GetWboitResource() { return &wboitData_; }

        // Csパーティクル用のカメラリソース
        GpuResource* GetPerViewResource() { return &perViewData_; }

        // 背景画像ハンドルを設定する
        void SetSkyboxTexture(const uint32_t& texture) {
            skyboxTextureIndex_ = texture;
            lightManager_.SetEnvironmentTexture(texture);
        }

        /// <summary>
        /// 背景画像のハンドルを取得
        /// </summary>
        const uint32_t& GetSkyboxTexture() const { return skyboxTextureIndex_; }

    public:

        // 画像描画
        void SubmitSprite(const Sprite* sprite, const std::string& passName = "DefaultPass");

        // テキスト描画
        void SubmitText(const Text* text, const std::string& passName = "DefaultPass");

        /// 通常モデル（ライトあり）
        void SubmitModel(const Model* model,WorldTransform& worldTransform,const float& alpha = 1.0f, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass");

        /// <summary>
        /// 加算ブレンドのモデル
        /// </summary>
        /// <param name="model">描画するモデル</param>
        /// <param name="worldTransform">ワールド行列</param>
        /// <param name="alpha">透明度</param>
        /// <param name="material">使用するマテリアルのバッファ。nullptrの場合はモデルのマテリアルを使う</param>
        /// <param name="passName">描画するパスの名前</param>
        void SubmitAddModel(const Model* model,WorldTransform& worldTransform,const float& alpha = 1.0f, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass");

        /// インスタンシング描画
        void SubmitInstancing(const Model* model,uint32_t numInstances, WorldTransforms& worldTransforms, const float& alpha = 1.0f, BlendMode blendMode = BlendMode::kBlendModeNormal, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass");

        /// <summary>
        /// コンピュートシェーダーで更新したパーティクル
        /// </summary>
        /// <param name="model">描画するモデル</param>
        /// <param name="numInstances">描画する数</param>
        /// <param name="particle">パーティクルのデータ</param>
        /// <param name="alpha">透明度</param>
        /// <param name="passName">描画するパスの名前</param>
        void SubmitParticleCS(const Model* model, uint32_t numInstances, SrvResource* particle, const float& alpha = 1.0f, const std::string& passName = "DefaultPass");

        /// スケルタルアニメーション
        void SubmitAnimation(const Model* model, WorldTransform& worldTransform, const float& alpha = 1.0f, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass", const Animator* animator = nullptr);

        /// スカイボックス
        void SubmitSkybox(const Model* model, WorldTransform& worldTransform, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass");

        /// シャドウマップ
        void SubmitShadowMap(const Model* model, WorldTransform& worldTransform, const std::string& passName = "ShadowPass");

        /// グリッド
        void SubmitGrid(const Model* model,WorldTransform& worldTransform, const std::string& passName = "DefaultPass");

        // デバック用ライン
        void SubmitDebugLine(const DebugRenderer* debugRenderer, const std::string& passName = "DefaultPass");

        // レイトレーシングでのモデル
        void SubmitRaytracingModel(Model* model, WorldTransform& worldTransform, std::vector<RefBuffer>* customRefBuffer = {}, Animator* animator = nullptr);

        // 破片の描画
        void SubmitFracture(const Model* model, FractureInstance& fractureInstance, const float& alpha = 1.0f, const GpuResource* material = nullptr, const std::string& passName = "DefaultPass");

        // レイトレの破片を描画
        void SubmitRaytracingFracture(Model* model, FractureInstance& fractureInstance, WorldTransform& worldTransform);

        // 静的なチャンクを1つにまとめたメッシュをレイトレで描画
        void SubmitRaytracingFractureStaticMesh(const FractureStaticMesh& staticMesh, WorldTransform& worldTransform);

        // 溶けて形が変わる氷のメッシュをレイトレで描画
        void SubmitRaytracingMeltingIce(const MeltingIceMesh& mesh, WorldTransform& worldTransform);

        /// <summary>
        /// ランタイムカットで作った破片の描画
        /// </summary>
        /// <param name="fractureInstance">描画する破片</param>
        /// <param name="material">使用するマテリアルのバッファ</param>
        /// <param name="alpha">透明度</param>
        /// <param name="passName">描画するパスの名前</param>
        void SubmitRuntimeCutFragments(FractureInstance& fractureInstance, const GpuResource* material, const float& alpha = 1.0f, const std::string& passName = "DefaultPass");

        /// <summary>
        /// ランタイムカットで作った氷の破片の描画
        /// </summary>
        /// <param name="fractureInstance">描画する破片</param>
        /// <param name="material">使用するマテリアルのバッファ</param>
        /// <param name="alpha">透明度</param>
        /// <param name="passName">描画するパスの名前</param>
        void SubmitRuntimeCutIceFragments(FractureInstance& fractureInstance, const GpuResource* material, const float& alpha = 1.0f, const std::string& passName = "DefaultPass");

        // psoの名前を取得
        const char* Get3dPsoName(Draw3dType type);
        const char* Get2dPsoName(Draw2dType type);

        // 描画コマンドのクリア
        void Clear() {
            draw2dQueueList_.clear();
            draw3dQueueList_.clear();
            translucentDrawQueueList_.clear();
            raytracingDrawQueueList_.clear();
        }

        /// <summary>
        /// 3D描画のキューを取得
        /// </summary>
        const std::map<std::string, std::map<RenderLayer, std::unordered_map<std::string, std::vector<Draw3dRequest>>>>& GetDraw3dQueue() const { return draw3dQueueList_; }

        /// <summary>
        /// 半透明描画のキューを取得
        /// </summary>
        const std::map<std::string, std::vector<Draw3dRequest>>& GetTranslucentQueue() const { return translucentDrawQueueList_; }

        /// <summary>
        /// 2D描画のキューを取得
        /// </summary>
        const std::map<std::string, std::map<RenderLayer, std::unordered_map<std::string, std::vector<Draw2dRequest>>>>& GetDraw2dQueue() const { return draw2dQueueList_; }

        /// <summary>
        /// レイトレーシングのキューを取得
        /// </summary>
        const std::vector<TLASInstanceData>& GetRaytracingQueue()  const { return raytracingDrawQueueList_; }

        /// レイトレーシングに積まれた描画コマンドが存在するか
        bool HasRaytracingDrawCalls() const { return !raytracingDrawQueueList_.empty(); }

    private:
        // コピー、ムーブは禁止
        RenderQueue(const RenderQueue&) = delete;
        RenderQueue& operator=(const RenderQueue&) = delete;
        RenderQueue(RenderQueue&&) = default;
        RenderQueue& operator=(RenderQueue&&) = default;

        // 2D描画コマンドのスタックメモリ [描画パス]->[PSO]->[描画コマンド]
        std::map<std::string, std::map<RenderLayer, std::unordered_map<std::string, std::vector<Draw2dRequest>>>> draw2dQueueList_;
        // 3D描画コマンドのスタックメモリ [描画パス]->[PSO]->[描画コマンド]
        std::map<std::string, std::map<RenderLayer, std::unordered_map<std::string, std::vector<Draw3dRequest>>>> draw3dQueueList_;
        // 半透明の描画コマンドのスタックメモリ
        std::map<std::string, std::vector<Draw3dRequest>> translucentDrawQueueList_;
        // レイトレーシングの描画コマンド
        std::vector<TLASInstanceData> raytracingDrawQueueList_;

        // カメラリソース
        Camera mainCamera_;
        Camera* cameraPtr_ = nullptr;
        const CameraForGPU* debugCameraData_ = nullptr;
        // ライトリソース
        LightManager lightManager_;
        // 平行光源
        DirectionalLight::DirectionalLightData directionalData_;
        // 背景画像ハンドル
        uint32_t skyboxTextureIndex_ = 0;

        // wboitデータ
        ConstantBuffer<WBOITData> wboitData_;
        // パーティクル用のデータ
        ConstantBuffer<PerView> perViewData_;

        // デバックカメラを使用するか
        bool useDebugCamera_ = false;

        // レイトレーシングをRayQueryで行うか
        bool useRayQuery_ = true;

    private:

        /// <summary>
        /// アルファ値で不透明・半透明のキューに振り分けて登録
        /// </summary>
        /// <param name="request">描画コマンド。passNameのパスに登録する</param>
        /// <param name="alpha">1.0fなら不透明、それ以外は半透明</param>
        void PushDraw3dRequest(const Draw3dRequest& request, float alpha);
    };
}