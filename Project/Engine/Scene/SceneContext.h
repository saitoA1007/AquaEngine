#pragma once

namespace GameEngine {

	// 前方宣言
	class Input;
	class InputCommand;
	class TextureManager;
	class FontManager;
	class ModelManager;
	class AnimationManager;
	class GameObjectManager;
	class EffectsManager;
	class RenderPassController;
	class RenderQueue;
	class PostEffectManager;
	class DebugRenderer;

	/// <summary>
	/// シーンが使うエンジン機能の束。シーン生成時にコンストラクタへ渡す
	/// </summary>
	struct SceneContext {
		// 入力
		Input* input = nullptr; // 純粋な入力処理
		InputCommand* inputCommand = nullptr; // 登録した入力処理

		// リソース管理
		TextureManager* textureManager = nullptr; // 画像
		FontManager* fontManager = nullptr; // フォント
		ModelManager* modelManager = nullptr; // モデル
		AnimationManager* animationManager = nullptr; // アニメーションデータ
		GameObjectManager* gameObjectManager = nullptr; // ゲームオブジェクト管理
		EffectsManager* effectsManager = nullptr; // エフェクトの管理

		// 描画
		RenderPassController* renderPassController = nullptr; // 描画パスを管理する
		RenderQueue* renderQueue = nullptr; // 描画コマンドを管理
		PostEffectManager* postEffectManager = nullptr; // ポストエフェクト管理

		// デバック
		DebugRenderer* debugRenderer = nullptr; // デバック描画機能
	};
}
