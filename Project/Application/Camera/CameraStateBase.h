#pragma once
#include <optional>
#include "Vector3.h"
#include "Application/Utils/IState.h"

// 前方宣言
class CameraController;

enum class CameraState {
	kLockOn,	 // ボスにロックオンするカメラ
	kFollow,	 // プレイヤーに追従するカメラ
	kEnterMovie, // 入りのムービーカメラ
	kClearMovie, // クリアのムービーカメラ
	kTitle,      // タイトルのカメラ

	kMaxCount
};

// 基準の画角
inline constexpr float kDefaultCameraFov = 0.45f;

/// <summary>
/// カメラの各状態で共有するデータ
/// </summary>
struct CameraCommonData {
	Vector3 idealPosition = {};
	Vector3 idealTarget = {};

	float targetFov = kDefaultCameraFov;

	// 注視点の追従
	float targetLerpRate = 0.1f;
	// 位置の追従
	float positionLerpRate = 0.07f;
	// Fovの補間
	float fovLerpRate = 0.05f;

	// 注視点との距離を保ったまま位置を補間するか
	bool keepDistance = false;

	// 切り替えた瞬間に補間せず理想の位置へ移動するか
	bool snapOnEnter = false;

	// カメラの遷移切り替え
	std::optional<CameraState> requestState = std::nullopt;
};

/// <summary>
/// カメラの状態の基底クラス
/// </summary>
class CameraStateBase : public IState<float> {
public:
	explicit CameraStateBase(CameraController* controller) : controller_(controller) {}
	~CameraStateBase() override = default;

	void Enter() override {}
	void Exit() override {}

	CameraCommonData& GetCommonData() { return commonData_; }

protected:
	CameraController* GetController() const { return controller_; }

private:
	CameraController* controller_ = nullptr;
	CameraCommonData commonData_;
};