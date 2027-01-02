#pragma once
#include <numbers>
#include "Application/Camera/CameraStateBase.h"

// 前方宣言
namespace GameEngine {
	class DebugParameter;
}

// 追跡カメラ
class FollowCameraState : public CameraStateBase {
public:
	/// <summary>
	/// 追従カメラの調整値を登録し、使用する音を取得する
	/// </summary>
	/// <param name="controller">状態を管理するコントローラー</param>
	/// <param name="param">パラメータの登録先</param>
	FollowCameraState(CameraController* controller, GameEngine::DebugParameter* param);

	/// <summary>
	/// 回転の慣性をリセットし、縦の角度を追従用の初期値に戻す
	/// </summary>
	void Enter() override;

	/// <summary>
	/// 入力で視点を回転させ、プレイヤーを追従する。ロックオン入力で状態を切り替える
	/// </summary>
	/// <param name="dt60">60FPSを基準にした経過時間の係数</param>
	void Update(float dt60) override;

private:
	// 距離
	float distance_ = 40.0f;
	float offsetY_ = 1.0f;

	// 回転の入力速度
	float rotateSpeed_ = 2.0f;
	// 回転の減衰率
	float rotateDamping_ = 0.88f;

	// Y軸回転の初期値
	float followRotateY_ = -1.2f;
	float followFov_ = kDefaultCameraFov;

	// Y軸回転の入力速度
	float rotateSpeedY_ = 1.5f;
	// Y軸回転の範囲
	float minRotateY_ = -std::numbers::pi_v<float> * 0.5f;
	float maxRotateY_ = -0.01f;

	// 入力し続けた時の最大速度の倍率
	float rotateMaxSpeedRate_ = 3.0f;
	// 最大速度に達するまでの入力時間
	float rotateAccelTime_ = 1.0f;

private:
	// 入力し続けている時間と向き
	struct HoldInput {
		float time = 0.0f;
		float dir = 0.0f;
	};

	// フォロー固有の回転慣性
	float rotateVelocityX_ = 0.0f;
	float rotateVelocityY_ = 0.0f;

	// 各軸の入力状態
	HoldInput holdX_;
	HoldInput holdY_;

	// ロックオンをオンにした時の音
	uint32_t lockOnInSH_ = 0;

private:
	// 入力し続けた時間に応じた目標回転速度を求める
	float CalcHoldRotateSpeed(float inputDir, float baseSpeed, HoldInput& hold);
};

// ロックオンカメラ
class LockOnCameraState : public CameraStateBase {
public:
	/// <summary>
	/// ロックオンカメラの調整値を登録し、使用する音を取得する
	/// </summary>
	/// <param name="controller">状態を管理するコントローラー</param>
	/// <param name="param">パラメータの登録先</param>
	LockOnCameraState(CameraController* controller, GameEngine::DebugParameter* param);

	/// <summary>
	/// プレイヤーとボスの位置から視点を求める。ロックオン入力で追従に戻る
	/// </summary>
	/// <param name="dt60">60FPSを基準にした経過時間の係数</param>
	void Update(float dt60) override;

private:
	// 敵が近くにいる時のFov
	float lockOnNearFov_ = 0.75f;
	// 敵から離れている時の通常Fov
	float lockOnFarFov_ = kDefaultCameraFov;

	// Fovが最大になる距離
	float lockOnFovMinDist_ = 5.0f;
	// Fovが最小になる距離
	float lockOnFovMaxDist_ = 35.0f;

	float minLockOnDistance_ = 20.0f;
	float lockOnPlayerOffsetY_ = 1.0f;
	float lockOnTargetOffsetY_ = 6.0f;
	// 旋回速度
	float lockOnRotateRate_ = 0.06f;

	// プレイヤーを収める画面の範囲(1で画面端、小さいほど内側)
	float playerViewMarginX_ = 0.8f;
	// 黒帯で上下が隠れるので横より狭くする
	float playerViewMarginY_ = 0.65f;
	// プレイヤーの大きさ
	float playerViewRadius_ = 1.5f;
	// カメラを後ろに下げる最大距離
	float maxPullBackDistance_ = 40.0f;

	// ロックオンをオフにした時の音
	uint32_t lockOnOutSH_ = 0;

private:
	// プレイヤーが画面内に収まるようにカメラの位置を補正する
	Vector3 KeepPlayerInView(const Vector3& eye, const Vector3& target, const Vector3& playerPos, float fovY) const;
};

// 入りのムービーカメラ
class EnterMovieCameraState : public CameraStateBase {
public:
	// カメラの状態
	enum class Phase {
		kMove,
		kWait,
	};

public:
	/// <summary>
	/// 登場ムービー用カメラの調整値を登録する
	/// </summary>
	/// <param name="controller">状態を管理するコントローラー</param>
	/// <param name="param">パラメータの登録先</param>
	EnterMovieCameraState(CameraController* controller, GameEngine::DebugParameter* param);

	/// <summary>
	/// ムービーの段階と経過時間を最初に戻す
	/// </summary>
	void Enter() override;

	/// <summary>
	/// 段階に応じて、登場するボスを映すカメラの位置と注視点を更新する
	/// </summary>
	/// <param name="dt60">60FPSを基準にした経過時間の係数</param>
	void Update(float dt60) override;
	
private:

	// カメラの動く時間
	float moveMaxTime_ = 2.0f;
	// カメラの待機時間
	float waitMaxTime_ = 1.0f;

	Vector3 movePos_ = { 0.0f,0.0f,0.0f };
	float moveOffsetY_ = 0.0f;
	float moveFov_ = 0.9f;

	Vector3 waitPos_ = { 0.0f,0.0f,0.0f };
	float waitFov_ = 0.7f;
private:

	float timer_ = 0.0f;

	Phase phase_ = Phase::kMove;
};

// クリアのムービーカメラ
class ClearMovieCameraState : public CameraStateBase {
public:
	/// <summary>
	/// 撃破ムービー用カメラの調整値を登録する
	/// </summary>
	/// <param name="controller">状態を管理するコントローラー</param>
	/// <param name="param">パラメータの登録先</param>
	ClearMovieCameraState(CameraController* controller, GameEngine::DebugParameter* param);

	/// <summary>
	/// 撃破ムービー用カメラに入った時の処理。現在は処理なし
	/// </summary>
	void Enter() override;

	/// <summary>
	/// 固定位置から撃破されたボスを映す
	/// </summary>
	/// <param name="dt60">60FPSを基準にした経過時間の係数</param>
	void Update(float dt60) override;

private:
	// カメラの位置
	Vector3 position_ = { 0.0f,10.0f,-35.0f };
	// ボスの位置からの注視点の高さ
	float targetOffsetY_ = 6.0f;
	// Fov
	float fov_ = 0.6f;
};

// タイトルカメラ
class TitleCameraState : public CameraStateBase {
public:
	/// <summary>
	/// タイトル用カメラの調整値を登録する
	/// </summary>
	/// <param name="controller">状態を管理するコントローラー</param>
	/// <param name="param">パラメータの登録先</param>
	TitleCameraState(CameraController* controller, GameEngine::DebugParameter* param);

	/// <summary>
	/// タイトル用カメラに入った時の処理。現在は処理なし
	/// </summary>
	void Enter() override;

	/// <summary>
	/// タイトル用カメラの更新処理。現在は処理なし
	/// </summary>
	/// <param name="dt60">60FPSを基準にした経過時間の係数</param>
	void Update(float dt60) override;

};