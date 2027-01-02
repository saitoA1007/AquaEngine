#pragma once
#include "SceneBase.h"

// エンジン機能をインクルード
#include "Camera.h"

#include "Application/Scene/Transition/Fade.h"
#include "Application/Camera/CameraController.h"

/// <summary>
/// ゲーム本編のシーン
/// </summary>
class GameScene : public GameEngine::SceneBase {
public:
	/// <summary>
	/// 入力コマンドと音量グループを登録し、ゲームに必要なオブジェクトを生成する
	/// </summary>
	/// <param name="context">シーンで使うエンジン機能</param>
	explicit GameScene(const GameEngine::SceneContext& context);

	/// <summary>
	/// デストラクタ
	/// </summary>
	~GameScene();

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="input"></param>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override {}

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	/// <returns></returns>
	std::string NextSceneName() override { return "Title"; }	

	/// <summary>
	/// 遷移する演出
	/// </summary>
	/// <returns></returns>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private: // シーン機能

	// メインカメラ
	std::unique_ptr<GameEngine::Camera> mainCamera_;

	// 操作カメラ
	CameraController* cameraController_ = nullptr;

private:

	/// <summary>
	/// 入力のコマンドを設定する
	/// </summary>
	void InputRegisterCommand();
};