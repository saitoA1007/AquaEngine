#pragma once
#include <array>
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "Application/Player/AttackLevel.h"

/// <summary>
/// プレイヤーの攻撃が当たった時のエフェクト。攻撃のレベルで大きさと色が変わる
/// </summary>
class PlayerHitAttackEffect : public GameEngine::GameObject {
public:
	/// <summary>
	/// テクスチャと平面モデルを受け取り、パラメータを登録する
	/// </summary>
	/// <param name="texture">エフェクトのテクスチャのハンドル</param>
	/// <param name="planeModel">平面モデル</param>
	PlayerHitAttackEffect(uint32_t texture, GameEngine::Model* planeModel);

	~PlayerHitAttackEffect() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	/// <summary>
	/// 指定した位置でエフェクトを開始する。攻撃のレベルで大きさと色を変える
	/// </summary>
	/// <param name="pos">発生させる位置</param>
	/// <param name="level">攻撃のレベル</param>
	void Start(Vector3 pos, AttackLevel level) {
		modelComponent_.worldTransform_.transform_.translate = pos;
		timer_ = 0.0f;
		SetActive(true);

		// レベルによって大きさと色を変える
		const LevelStyle& style = kLevelStyles[ToAttackLevelIndex(level)];
		modelComponent_.materialData_->color = style.color;
		modelComponent_.worldTransform_.transform_.scale = Vector3(style.scale, style.scale, 1.0f);
	}

private:

	// 攻撃のレベルごとの見た目
	struct LevelStyle {
		float scale;
		Vector4 color;
	};

	static constexpr std::array<LevelStyle, kAttackLevelCount> kLevelStyles = { {
		{ 5.0f,  { 0.0f,0.0f,1.0f,0.7f } }, // 蒼
		{ 10.0f, { 1.0f,1.0f,0.0f,0.7f } }, // 黄
		{ 15.0f, { 1.0f,0.0f,0.0f,0.7f } }, // 赤
	} };

	float maxTime_ = 1.0f;

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// モデル
	GameEngine::ModelComponent modelComponent_;

	float timer_ = 0.0f;

	float rotateSpeed_ = 5.0f;
};