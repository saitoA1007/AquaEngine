#pragma once
#include <unordered_map>
#include <random>
#include "GameObject.h"
#include "Camera.h"
#include "InputCommand.h"
#include "WorldTransform.h"
#include "DebugParameter.h"
#include "CameraStateBase.h"
#include "Application/Utils/StateMachine.h"

/// <summary>
/// カメラの状態を切り替えながら、位置、注視点、画角を補間して動かすクラス
/// </summary>
class CameraController : public GameEngine::GameObject {
public:
	/// <summary>
	/// カメラの生成と、パラメータと各状態の登録をおこなう
	/// </summary>
	/// <param name="inputCommand">入力コマンド</param>
	/// <param name="targetWorld">注視対象のワールド行列</param>
	/// <param name="playerWorld">プレイヤーのワールド行列</param>
	CameraController(GameEngine::InputCommand* inputCommand, const GameEngine::WorldTransform* targetWorld, const GameEngine::WorldTransform* playerWorld);

	~CameraController() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

public:

	/// <summary>
	/// カメラデータ
	/// </summary>
	/// <returns></returns>
	GameEngine::Camera& GetCamera() const { return *camera_.get(); }

	/// <summary>
	/// カメラの状態切り替え
	/// </summary>
	/// <param name="state">状態</param>
	void SetChangeState(CameraState state) {
		if (states_.GetCurrentKey() == state) { return; }
		requestState_ = state;
	}

	/// <summary>
	/// カメラのワールド行列を取得
	/// </summary>
	Matrix4x4 GetWorldMatrix() const { return camera_->GetWorldMatrix(); }

	/// <summary>
	/// 入力機能を取得
	/// </summary>
	GameEngine::InputCommand* GetInputCommand() const { return inputCommand_; }

	/// <summary>
	/// 注視対象のワールド行列を取得
	/// </summary>
	const GameEngine::WorldTransform* GetTargetWorld() const { return targetWorld_; }

	/// <summary>
	/// プレイヤーのワールド行列を取得
	/// </summary>
	const GameEngine::WorldTransform* GetPlayerWorld() const { return playerWorld_; }

	/// <summary>
	/// 視点操作による回転角度への参照を取得
	/// </summary>
	Vector2& GetRotateMove() { return rotateMove_; }

	// 黒帯を表示させるか
	bool UseLetterBoxUI() const { return states_.GetCurrentKey() == CameraState::kLockOn; }

	// ロックオン中か
	bool IsLockOn() const { return states_.GetCurrentKey() == CameraState::kLockOn; }

	// 視点操作の反転設定
	void SetInvertX(bool isInvert) { isInvertX_ = isInvert; }
	void SetInvertY(bool isInvert) { isInvertY_ = isInvert; }
	bool IsInvertX() const { return isInvertX_; }
	bool IsInvertY() const { return isInvertY_; }

	/// <summary>
	/// カメラシェイクを開始
	/// </summary>
	/// <param name="intensity">揺れの強さ</param>
	/// <param name="duration">揺れる時間</param>
	void StartShake(float intensity, float duration);

private:
	// カメラの初期位置
	static constexpr Vector3 kInitialPosition = { 0.0f,4.0f,-10.0f };

	GameEngine::InputCommand* inputCommand_ = nullptr;
	const GameEngine::WorldTransform* targetWorld_ = nullptr;
	const GameEngine::WorldTransform* playerWorld_ = nullptr;

	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// カメラ
	std::unique_ptr<GameEngine::Camera> camera_;
	Vector3 position_ = kInitialPosition;
	Vector3 currentTarget_ = { 0.0f,0.0f,0.0f };

	// 回転の移動量
	Vector2 rotateMove_ = { 3.1f,1.0f };

	float currentFov_ = kDefaultCameraFov;

	float targetFov_ = kDefaultCameraFov;

	// 視点操作の反転
	bool isInvertX_ = false;
	bool isInvertY_ = false;

	// 外部からのカメラの遷移切り替え
	std::optional<CameraState> requestState_ = std::nullopt;

	// 各カメラの状態
	StateMachine<CameraState, CameraStateBase> states_;

	// 切り替え直後に補間せず理想の位置へ移動するか
	bool isSnapRequest_ = false;

	// カメラシェイク
	float shakeIntensity_ = 0.0f;
	float shakeDuration_ = 0.0f;
	float shakeTimer_ = 1.0f; // 1.0f以上で停止中
	// 揺れの基準の距離
	float shakeReferenceDistance_ = 15.0f;
	std::mt19937 randomEngine_{ std::random_device{}() };
private:

	// 揺れの量を更新して取得
	Vector3 UpdateShake();

	// 状態を切り替えた直後に、補間せずに移動するかを設定する
	void ApplySnapOnEnter();

	/// <summary>
	/// カメラをターゲットの方向に向かせる
	/// </summary>
	/// <param name="eye">カメラの位置</param>
	/// <param name="center">ターゲットの位置</param>
	/// <param name="up">向き</param>
	/// <returns></returns>
	Matrix4x4 LookAt(const Vector3& eye, const Vector3& center, const Vector3& up);
};