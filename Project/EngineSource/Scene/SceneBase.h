#pragma once
#include "IScene.h"
#include "SceneContext.h"

// 派生シーンが使うエンジン機能
#include "Input.h"
#include "InputCommand.h"
#include "TextureManager.h"
#include "FontManager.h"
#include "ModelManager.h"
#include "AnimationManager.h"
#include "GameObjectManager.h"
#include "EffectsManager.h"
#include "RenderQueue.h"
#include "RenderPass/RenderPassController.h"
#include "DebugRenderer.h"
#include "PostProcess/PostEffectManager.h"

namespace GameEngine {

	/// <summary>
	/// シーンの基底クラス。エンジン機能と終了状態を持つ
	/// </summary>
	class SceneBase : public IScene {
	public:
		explicit SceneBase(const SceneContext& context) : context_(context) {}

		/// <summary>
		/// 終了したことを伝える
		/// </summary>
		bool IsFinished() const override { return isFinished_; }

	protected:
		// シーンを終了させる
		void Finish() { isFinished_ = true; }

		// 入力
		Input* GetInput() const { return context_.input; }
		InputCommand* GetInputCommand() const { return context_.inputCommand; }

		// リソース管理
		TextureManager* GetTextureManager() const { return context_.textureManager; }
		FontManager* GetFontManager() const { return context_.fontManager; }
		ModelManager* GetModelManager() const { return context_.modelManager; }
		AnimationManager* GetAnimationManager() const { return context_.animationManager; }
		GameObjectManager* GetGameObjectManager() const { return context_.gameObjectManager; }
		EffectsManager* GetEffectsManager() const { return context_.effectsManager; }

		// 描画
		RenderPassController* GetRenderPassController() const { return context_.renderPassController; }
		RenderQueue* GetRenderQueue() const { return context_.renderQueue; }
		PostEffectManager* GetPostEffectManager() const { return context_.postEffectManager; }

		// デバック
		DebugRenderer* GetDebugRenderer() const { return context_.debugRenderer; }

	private:
		// エンジン機能
		SceneContext context_;
		// 終了処理
		bool isFinished_ = false;
	};
}
