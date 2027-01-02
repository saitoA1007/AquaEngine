#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "Collider.h"
#include "ParticleBehavior.h"

/// <summary>
/// ボスの風攻撃。当たり判定と風のパーティクルを動かす
/// </summary>
class WindAttack : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルと風のパーティクルを受け取り、待機位置と当たり判定を設定する
	/// </summary>
	/// <param name="model">使用するモデル</param>
	/// <param name="windParticle">風の軌跡のパーティクル</param>
	WindAttack(GameEngine::Model* model, GameEngine::ParticleBehavior* windParticle);

	~WindAttack() = default;

	// 初期化
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	// 開始するための状態を設定
	void Start(Vector3 pos, Vector3 startDir, Vector3 endDir, float maxTime) {
		modelComponent_.worldTransform_.transform_.translate = pos;
		startDir_ = startDir;
		endDir_ = endDir;
		maxTime_ = maxTime;
		timer_ = 0.0f;
		SetActive(true);
		// 当たり判定を有効化
		collider_.SetActive(true);

		// 風の演出を設定
		if (windParticle_ != nullptr) {
			windParticle_->SetEmitterPos(modelComponent_.worldTransform_.transform_.translate);
			windParticle_->SetDirection(startDir_);
			windParticle_->SetIsLoop(true);
		}
	}

	// 攻撃を途中で止め、残っているパーティクルも消す
	void Stop();

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// obbの当たり判定
	GameEngine::OBBCollider collider_;

	float timer_ = 0.0f;

	float maxTime_ = 2.0f;

	Vector3 startDir_ = { 0.0f,0.0f,-1.0f };
	Vector3 endDir_ = { 0.0f,0.0f,-1.0f };

	// 風の軌跡を表すパーティクル
	GameEngine::ParticleBehavior* windParticle_ = nullptr;

private:

	// 当たり判定
	Vector3 colliderSize_ = {1.0f,1.0f,16.0f};
	Vector3 colliderAnchor_ = { 0.5f,0.5f,0.0f };

private:

	// 当たり判定
	void OnCollisionEnter([[maybe_unused]] const GameEngine::CollisionResult& result);
};