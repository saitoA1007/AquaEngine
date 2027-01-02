#pragma once
#include "Scene/IScene.h"
#include "Scene/SceneContext.h"

// 派生シーンが使うエンジン機能
#include "Input/Input.h"
#include "Input/InputCommand.h"
#include "Graphics/Texture/TextureManager.h"
#include "2D/FontManager.h"
#include "3D/Model/ModelManager.h"
#include "3D/Animation/AnimationManager.h"
#include "Objects/GameObjectManager.h"
#include "Effects/EffectsManager.h"
#include "Renderer/Queue/RenderQueue.h"
#include "Graphics/RenderPass/RenderPassController.h"
#include "Graphics/Debug/DebugRenderer.h"
#include "Renderer/PostProcess/PostEffectManager.h"

namespace GameEngine {

	/// <summary>
	/// シーンの基底クラス。エンジン機能と終了状態を持つ
	/// </summary>
	class SceneBase : public IScene {
	public:
		/// <summary>
		/// シーンで使うエンジン機能を受け取る
		/// </summary>
		/// <param name="context">シーンで使うエンジン機能</param>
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

		/// <summary>
		/// フォント管理を取得
		/// </summary>
		FontManager* GetFontManager() const { return context_.fontManager; }

		/// <summary>
		/// モデル管理を取得
		/// </summary>
		ModelManager* GetModelManager() const { return context_.modelManager; }

		/// <summary>
		/// アニメーション管理を取得
		/// </summary>
		AnimationManager* GetAnimationManager() const { return context_.animationManager; }

		/// <summary>
		/// ゲームオブジェクト管理を取得
		/// </summary>
		GameObjectManager* GetGameObjectManager() const { return context_.gameObjectManager; }

		/// <summary>
		/// エフェクト管理を取得
		/// </summary>
		EffectsManager* GetEffectsManager() const { return context_.effectsManager; }

		// 描画
		RenderPassController* GetRenderPassController() const { return context_.renderPassController; }

		/// <summary>
		/// 描画の登録先を取得
		/// </summary>
		RenderQueue* GetRenderQueue() const { return context_.renderQueue; }

		/// <summary>
		/// ポストエフェクト管理を取得
		/// </summary>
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
