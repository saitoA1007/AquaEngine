#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"

/// <summary>
/// パラメータ機能とモデル描画の動作を確認するテスト用オブジェクト
/// </summary>
class Test : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルを受け取り、確認用のパラメータを登録する
	/// </summary>
	/// <param name="model">使用するモデル</param>
	Test(GameEngine::Model* model);

	~Test() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{"Test"};

	float testFloat_ = 0.0f;
	Vector3 testPos_ = {};

	// モデル
	GameEngine::ModelComponent modelComponent_;
};