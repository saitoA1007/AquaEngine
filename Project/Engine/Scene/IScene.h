#pragma once
#include <string>
#include <memory>
#include "Scene/ITransitionEffect.h"

namespace GameEngine {

	/// <summary>
	/// シーンのインターフェース。SceneManagerはこの型を通してシーンを扱う
	/// </summary>
	class IScene {
	public:
		/// <summary>
		/// デストラクタ
		/// </summary>
		virtual ~IScene() = default;

		/// <summary>
		/// 初期化処理
		/// </summary>
		virtual void Initialize() = 0;

		/// <summary>
		/// 更新処理
		/// </summary>
		virtual void Update() = 0;

		/// <summary>
		/// デバック時、処理して良いものを更新する
		/// </summary>
		virtual void DebugUpdate() = 0;

		/// <summary>
		/// 描画処理
		/// </summary>
		virtual void Draw() = 0;

		/// <summary>
		/// 終了したことを伝える
		/// </summary>
		virtual bool IsFinished() const = 0;

		/// <summary>
		/// 次のシーン遷移する場面の名前を取得
		/// </summary>
		/// <returns>次のシーン名</returns>
		virtual std::string NextSceneName() = 0;

		// 遷移クラス
		virtual std::unique_ptr<ITransitionEffect> GetTransitionEffect() = 0;

	protected:
		IScene() = default;
		IScene(const IScene&) = delete;
		IScene& operator=(const IScene&) = delete;
	};
}
