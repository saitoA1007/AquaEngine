#pragma once
#include "3D/Transform/WorldTransform.h"

namespace GameEngine {

	class Input;
	class RenderQueue;
	class Model;
	class DebugCamera;
	class DebugRenderer;

	/// <summary>
	/// デバックカメラやデバック描画の表示を切り替えるメニューバー
	/// </summary>
	class ViewOptionsBar {
	public:
		/// <summary>
		/// デバックカメラとグリッドを生成する
		/// </summary>
		/// <param name="input">入力機能</param>
		/// <param name="renderQueue">描画の登録先</param>
		/// <param name="debugRenderer">デバック描画</param>
		/// <param name="gridModel">グリッドのモデル</param>
		ViewOptionsBar(Input* input, RenderQueue* renderQueue, DebugRenderer* debugRenderer, Model* gridModel);

		/// <summary>
		/// デストラクタ
		/// </summary>
		~ViewOptionsBar();

		/// <summary>
		/// デバックカメラとデバック描画の表示を切り替えるメニューを描画する
		/// </summary>
		void Run();

		/// <summary>
		/// デバックカメラを取得
		/// </summary>
		DebugCamera* GetDebugCamera() { return debugCamera_.get(); }

	private:
		// デバック画面の描画
		bool isDebugView_ = true;

		// デバック描画を表示
		bool isDebugDraw_ = true;

		// レイトレーシングをRayQueryでおこなう
		bool useRayQuery_ = true;

		// 描画コマンド
		RenderQueue* renderQueue_ = nullptr;
		// デバック描画機能
		DebugRenderer* debugRenderer_ = nullptr;

		// グリッドを描画するためのモデル
		Model* gridModel_;
		WorldTransform gridWorldTransform_;

		// デバックカメラ
		std::unique_ptr<DebugCamera> debugCamera_;
	};
}
