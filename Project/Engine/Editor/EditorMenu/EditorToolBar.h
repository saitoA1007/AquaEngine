#pragma once
#include "Graphics/Texture/TextureManager.h"

namespace GameEngine {

	enum class ScenePlayMode {
		kPlay,  // 再生
		kStop,  // 停止
	};

	/// <summary>
	/// シーンの再生、一時停止、停止を操作するツールバー
	/// </summary>
	class EditorToolBar {
	public:

		/// <summary>
		/// 再生、一時停止などのボタンに使う画像を登録する
		/// </summary>
		/// <param name="textureManager">テクスチャの管理機能</param>
		EditorToolBar(GameEngine::TextureManager* textureManager);

		/// <summary>
		/// デストラクタ
		/// </summary>
		~EditorToolBar();

		/// <summary>
		/// 初期化処理。現在は処理なし
		/// </summary>
		void Initialize();

		/// <summary>
		/// 再生、一時停止、停止のボタンを描画し、実行状態を切り替える
		/// </summary>
		void Run();

		// 状態取得
		ScenePlayMode GetPlayMode() const { return playMode_; }

		// 更新しているかを取得
		bool GetIsActiveUpdate() const;

		// 一時停止を取得する
		bool GetIsPauce() const { return isPause_; }

	private:
		D3D12_GPU_DESCRIPTOR_HANDLE playImagesrvHandle_;
		D3D12_GPU_DESCRIPTOR_HANDLE pauseImagesrvHandle_;
		D3D12_GPU_DESCRIPTOR_HANDLE stopImagesrvHandle_;

		// 実行状態を管理する
		ScenePlayMode playMode_ = ScenePlayMode::kStop;

		bool isPause_ = false;

	private:

		/// <summary>
		/// ショートカットキーでも行えるようにする
		/// </summary>
		void UpdateShortcutsKey();
	};
}
