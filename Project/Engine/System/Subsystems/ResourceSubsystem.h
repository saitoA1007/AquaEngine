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
        ResourceSubsystem();
        ~ResourceSubsystem();

        void Initialize() override;
        void Finalize()   override;


        /// リソースの一括ロード
        void LoadAllResources();

        TextureManager* GetTextureManager()   const { return textureManager_.get(); }
        FontManager* GetFontManager()         const { return fontManager_.get(); }
        ModelManager* GetModelManager()     const { return modelManager_.get(); }
        AnimationManager* GetAnimationManager() const { return animationManager_.get(); }
        GameParamEditor* GetGameParamEditor() const { return gameParamEditor_.get(); }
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