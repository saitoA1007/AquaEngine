#pragma once
#include "GameObject.h"
#include "Collider.h"
#include "DebugParameter.h"
#include "DestructibleObject.h"

/// <summary>
/// 破壊オブジェクトの動作を確認するテスト用オブジェクト
/// </summary>
class TestFructure : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルを受け取り、破壊を確認するための当たり判定を設定する
	/// </summary>
	/// <param name="model">使用するモデル</param>
	TestFructure(GameEngine::Model* model);

	~TestFructure() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "TestFructure" };

	// 球の当たり判定
	GameEngine::SphereCollider testCollider_;
	Vector3 testPos_ = { 3.0f,0.0f,0.0f };
	float radius_ = 1.0f;

	// 破片
	GameEngine::DestructibleObject destructibleObject_;
};