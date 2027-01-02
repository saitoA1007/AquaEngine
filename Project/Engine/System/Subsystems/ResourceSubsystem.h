#pragma once
#include "System/Base/EngineSubsystemBase.h"

#include "Graphics/Texture/TextureManager.h"
#include "2D/FontManager.h"
#include "3D/Model/ModelManager.h"
#include "3D/Animation/AnimationManager.h"
#include "Audio/AudioManager.h"
#include "Parameter/GameParamEditor.h"
#include "Effects/EffectsManager.h"

namespace GameEngine {

    /// <summary>
    /// リソース管理機能
    /// </summary>
    class ResourceSubsystem : public EngineSubsystemBase {
    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        ResourceSubsystem();

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~ResourceSubsystem();

        /// <summary>
        /// テクスチャやモデルなど、リソースの管理機能を作成する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// 音声、フォント、テクスチャの管理機能を終了する
        /// </summary>
        void Finalize()   override;


        /// リソースの一括ロード
        void LoadAllResources();

        /// <summary>
        /// テクスチャ管理を取得
        /// </summary>
        TextureManager* GetTextureManager()   const { return textureManager_.get(); }

        /// <summary>
        /// フォント管理を取得
        /// </summary>
        FontManager* GetFontManager()         const { return fontManager_.get(); }

        /// <summary>
        /// モデル管理を取得
        /// </summary>
        ModelManager* GetModelManager()     const { return modelManager_.get(); }

        /// <summary>
        /// アニメーション管理を取得
        /// </summary>
        AnimationManager* GetAnimationManager() const { return animationManager_.get(); }

        /// <summary>
        /// パラメータ管理を取得
        /// </summary>
        GameParamEditor* GetGameParamEditor() const { return gameParamEditor_.get(); }

        /// <summary>
        /// エフェクト管理を取得
        /// </summary>
        EffectsManager* GetEffectsManager() const { return effectsManager_.get(); }

    private:

        // 画像データ管理
        std::unique_ptr<TextureManager> textureManager_;
        // フォントデータ管理
        std::unique_ptr<FontManager> fontManager_;
        // モデルデータ管理
        std::unique_ptr<ModelManager> modelManager_;
        // アニメーションデータ管理
        std::unique_ptr<AnimationManager> animationManager_;
        // パラメータシステム
        std::unique_ptr<GameParamEditor> gameParamEditor_;
        // エフェクトの管理
        std::unique_ptr<EffectsManager> effectsManager_;
    };
}