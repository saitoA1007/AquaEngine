#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"

/// <summary>
/// 上下に動いて対象を指し示す矢印のUI
/// </summary>
class ArrowUI : public GameEngine::GameObject {
public:
	/// <summary>
	/// 矢印のテクスチャとモデルを受け取り、マテリアルを設定する
	/// </summary>
	/// <param name="name">パラメータのグループ名</param>
	/// <param name="texture">使用するテクスチャのハンドル</param>
	/// <param name="model">使用するモデル</param>
	ArrowUI(std::string name, uint32_t texture, GameEngine::Model* model);

	~ArrowUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:

	float maxTime_ = 1.0f;

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// モデル
	GameEngine::ModelComponent modelComponent_;

	float timer_ = 0.0f;
};