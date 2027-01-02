#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "IceMaterial.h"

/// <summary>
/// 氷のマテリアルの見た目を確認するデモ
/// </summary>
class IceDemo : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルを受け取り、氷のマテリアルのパラメータを登録する
	/// </summary>
	/// <param name="name">パラメータのグループ名</param>
	/// <param name="model">使用するモデル</param>
	IceDemo(std::string name, GameEngine::Model* model);

	~IceDemo() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// デバックの更新
	void DebugUpdate() override;

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;

	// モデル
	GameEngine::ModelComponent modelComponent_;
};