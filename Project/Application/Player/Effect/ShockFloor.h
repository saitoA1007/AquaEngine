#pragma once
#include "GameObject.h"
#include "ModelComponent.h"

/// <summary>
/// 地面に広がるひび割れのエフェクト。ディゾルブで消える
/// </summary>
class ShockFloor : public GameEngine::GameObject {
public:
	/// <summary>
	/// 指定した位置に、床のひび割れのエフェクトを生成する
	/// </summary>
	/// <param name="model">ひび割れを表示するモデル</param>
	/// <param name="crackGH">ひび割れのテクスチャのハンドル</param>
	/// <param name="dissolveTexture">ディゾルブに使うテクスチャのハンドル</param>
	/// <param name="pos">発生させる位置</param>
	ShockFloor(GameEngine::Model* model, uint32_t crackGH, uint32_t dissolveTexture, Vector3 pos);

	~ShockFloor() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 地面モデル
	GameEngine::ModelComponent floorModelComponent_;

	float maxTime_ = 1.8f;

	float timer_ = 0.0f;
};