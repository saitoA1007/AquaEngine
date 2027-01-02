#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "IceMaterial.h"
#include "DestructibleObject.h"

// 前方宣言
class CameraController;

// 壁の調整値
struct WallParameter {
	// モデルの大きさ
	Vector3 modelScale = { 2.0f,2.0f,1.5f };

	// 当たり判定の大きさ
	Vector3 colliderSize = { 10.0f,100.0f,0.5f };

	// 復活するまでの時間
	float respawnTime = 3.0f;

	// 破壊された時に戻す割合
	float reassembleDestroyedRatio = 0.4f;

	// 破片が着地する地面の位置
	float floorPosY = 0.0f;

	// プレイヤーの突進が当たった時の揺れの強さ
	float hitShakeIntensity = 0.15f;
	// 揺れる時間
	float shakeDuration = 0.3f;

	// プレイヤーの突進が当たった時の振動の強さ
	float hitVibrationIntensity = 0.8f;
	// 振動する時間
	float hitVibrationDuration = 0.2f;
};

/// <summary>
/// ステージの壁。壊れると一定時間後に復活する
/// </summary>
class Wall : public GameEngine::GameObject {
public:
	/// <summary>
	/// モデルと共通の調整値を受け取り、当たり判定を設定する
	/// </summary>
	/// <param name="model">壁のモデル</param>
	/// <param name="fractureModel">破壊用に分割したモデル</param>
	/// <param name="parameter">全ての壁で共通の調整値</param>
	Wall(GameEngine::Model* model, GameEngine::Model* fractureModel, const WallParameter* parameter);

	~Wall() = default;

	// 初期化
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 位置と向きを設定する
	void SetParameter(const Transform& transform);

	// 調整値を大きさや当たり判定に反映する
	void ApplyParameter();

	// カメラを設定
	void SetCamera(CameraController* camera) { camera_ = camera; }

	// 壁が壊れているか
	bool IsBroken() const { return isBreakIce_ || destructObject_.IsReassembling(); }

private:
	// 壁の調整値
	const WallParameter* parameter_ = nullptr;

	// カメラ機能
	CameraController* camera_ = nullptr;

	// モデル
	//GameEngine::ModelComponent modelComponent_;

	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;

	// 下に存在する壁
	GameEngine::ModelComponent underWallModelComponent_;

	// タイマー
	float respawnTimer_ = 0.0f;

	// obbの当たり判定
	GameEngine::OBBCollider collider_;

	// 氷の状態
	bool isBreakIce_ = false;

	// 壁が壊れた時の音
	uint32_t clackSH_ = 0;

	// 破片のモデル
	GameEngine::DestructibleObject destructObject_;

private:

	// 当たり判定
	void OnCollisionEnter([[maybe_unused]] const GameEngine::CollisionResult& result);
};