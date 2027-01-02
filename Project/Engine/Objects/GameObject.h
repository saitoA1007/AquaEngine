#pragma once
#include <cstdint>
#include "Objects/IGameObject.h"
#include "Renderer/Queue/RenderQueue.h"

namespace GameEngine {

	/// <summary>
	/// ゲームオブジェクトの基底クラス
	/// </summary>
	class GameObject : public IGameObject {
	public:
		// 静的初期化
		static void StaticInitialize(RenderQueue* renderQueue) {
			sRenderQueue = renderQueue;
		}

		/// <summary>
		/// 初期化処理。必要なオブジェクトだけオーバーライドする
		/// </summary>
		void Initialize() override {}

		/// <summary>
		/// 更新処理。必要なオブジェクトだけオーバーライドする
		/// </summary>
		void Update() override {}

		/// <summary>
		/// 描画処理。必要なオブジェクトだけオーバーライドする
		/// </summary>
		void Draw() override {}

		/// <summary>
		/// デバック時の更新処理。必要なオブジェクトだけオーバーライドする
		/// </summary>
		void DebugUpdate() override {}

	public:
		// 更新処理順
		int32_t GetUpdateOrder() const override { return updateOrder_; }
		void SetUpdateOrder(int32_t order) { updateOrder_ = order; }

		// 有効状態
		bool IsActive() const override { return isActive_; }
		void SetActive(bool active) override { isActive_ = active; }

		// 削除管理
		bool IsDead() const override { return isDead_; }
		void Destroy() override { isDead_ = true; }

	protected:
		// 描画機能
		static RenderQueue* GetRenderQueue() { return sRenderQueue; }

	private:
		// 描画機能
		static RenderQueue* sRenderQueue;

		// 更新処理順
		int32_t updateOrder_ = 1;
		// 有効状態
		bool isActive_ = true;
		// 削除管理
		bool isDead_ = false;
	};
}
