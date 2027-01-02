#pragma once
#include "GameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "IceMaterial.h"
#include "DestructibleObject.h"
#include "Collider.h"
#include "InputCommand.h"

/// <summary>
/// 球をぶつけて破壊オブジェクトの壊れ方を確認するデモ
/// </summary>
class FructureDemo : public GameEngine::GameObject {
public:
	/// <summary>
	/// 入力機能とモデルを受け取り、当たり判定とパラメータを設定する
	/// </summary>
	/// <param name="name">パラメータのグループ名</param>
	/// <param name="inputCommand">入力コマンド</param>
	/// <param name="model">使用するモデル</param>
	FructureDemo(std::string name, GameEngine::InputCommand* inputCommand, GameEngine::Model* model);

	~FructureDemo() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// デバックの更新
	void DebugUpdate() override;

public:

	// リセット
	void Reset() {
		destructibleObject_.Reassemble();
	}

	// 球の操作を受け付けるか。他のデモを表示している間は止める
	void SetInputEnabled(bool isEnabled) { isInputEnabled_ = isEnabled; }

	// 当たり判定の球の位置と半径。リリース版で球を描くのに使う
	const Vector3& GetTestPosition() const { return testPos_; }
	float GetTestRadius() const { return radius_; }

	// 破壊オブジェクトの氷のマテリアル
	GameEngine::IceMaterial& GetIceMaterial() { return destructibleObject_.iceMaterial_; }

	// 破壊された割合
	float GetDestroyedRatio() const { return destructibleObject_.GetDestroyedRatio(); }

private:
	// 入力機能
	GameEngine::InputCommand* inputCommand_ = nullptr;

	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;

	// 破片
	GameEngine::DestructibleObject destructibleObject_;

	// カメラ基準
	Vector3 cameraForwardXZ_ = { 0.0f,0.0f,1.0f };
	Vector3 cameraRightXZ_ = { 1.0f,0.0f,0.0f };

	// 球の当たり判定
	GameEngine::SphereCollider testCollider_;
	Vector3 testPos_ = { 3.0f,0.0f,0.0f };
	float radius_ = 1.0f;;

	// 球の操作を受け付けるか
	bool isInputEnabled_ = true;

private:

	// 移動
	void Move();

	/// <summary>
	/// カメラの向きを基準にした移動方向のベクトルを更新する
	/// </summary>
	void UpdateCameraBasis();
};