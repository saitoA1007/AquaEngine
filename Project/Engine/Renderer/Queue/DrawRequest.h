#pragma once
#include <string>

namespace GameEngine {

    class Model;
    class Sprite;
    class Text;
    class WorldTransform;
    class WorldTransforms;
    class GpuResource;
    class SrvResource;
    class DebugRenderer;
    class FractureInstance;
    class Animator;

    // 描画レイヤー（実行優先順位。数値が小さいほど先に描画）
    enum class RenderLayer : uint32_t {
        kShadow = 0,
        kSkybox = 10,
        kGrid = 20,
        kOpaque = 30,
        kAnimation = 40,
        kTranslucent = 100,
        kDebug = 200,
        kSprite = 250,
    };

    // 3D描画のモード
    enum class Draw3dType {
        kDefault,        // 通常モデルを描画用
        kDefaultAdd,
        kInstancing,     // インスタンシング描画用
        kInstancingAdd,
        kInstancingWboit,
        kParticleCS,     // GPUパーティクル
        kAnimation,      // アニメーション描画用
        kSkybox,         // スカイボックスの描画用
        kShadowMap,      // シャドウマップ用
        kGrid,           // デバックのグリッド描画用
        kDebugLine,      // デバックのライン描画用
        kFracture,       // 破片の描画
        kRuntimeCutFragments, // 動的な破片
        kRuntimeCutIceFragments, // 氷の動的な破片
    };

    enum class Draw2dType {
        kNormal,
        kAdd,
        kText,
    };

    // 描画に使用するリソース
    struct Draw3dRequest {
        Draw3dType type = Draw3dType::kDefault;
        RenderLayer layer = RenderLayer::kOpaque;
        std::string passName = "DefaultPass";

        const Model* model = nullptr;
        WorldTransform* worldTransform = nullptr;
        // インスタンシング描画
        uint32_t numInstances = 1;
        WorldTransforms* worldTransforms = nullptr;

        // 破片のデータ
        FractureInstance* fractureInstance = nullptr;

        // 個体ごとのアニメーション状態
        const Animator* animator = nullptr;

        // マテリアル
        const GpuResource* material = nullptr;

        // GPUパーティクル
        const SrvResource* particleCsResource = nullptr;

        // デバック用のラインデータ
        const DebugRenderer* debugRenderer = nullptr;
    };

    // 2D描画に使用するリソース
    struct Draw2dRequest {
        Draw2dType type = Draw2dType::kNormal;
        RenderLayer layer = RenderLayer::kSprite;
        std::string passName = "DefaultPass";

        const Sprite* sprite = nullptr;
        const Text* text = nullptr;
    };
}

 