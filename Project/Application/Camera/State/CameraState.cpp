#include "pch.h"
#include "CameraState.h"
#include "Application/Camera/CameraController.h"
#include "EasingManager.h"
#include "FpsCounter.h"
#include "ScreenSize.h"
#include "DebugParameter.h"
#include "AudioManager.h"
using namespace GameEngine;

//======================================================================
// 追跡カメラ
//======================================================================

FollowCameraState::FollowCameraState(CameraController* controller, GameEngine::DebugParameter* param) : CameraStateBase(controller) {
	std::string subGroup = "Follow";
	int index = 0;
	param->Register("PositionLerpRate", GetCommonData().positionLerpRate, index++, subGroup);
	param->Register("TargetLerpRate", GetCommonData().targetLerpRate, index++, subGroup);
	param->Register("OffsetY", offsetY_, index++, subGroup);
	param->Register("Distance", distance_, index++, subGroup);
	param->Register("RotateSpeed", rotateSpeed_, index++, subGroup);
	param->Register("RotateDamping", rotateDamping_, index++, subGroup);
	param->Register("RotateY", followRotateY_, index++, subGroup);
	param->Register("Fov", followFov_, index++, subGroup);
	param->Register("RotateSpeedY", rotateSpeedY_, index++, subGroup);
	param->Register("MinRotateY", minRotateY_, index++, subGroup);
	param->Register("MaxRotateY", maxRotateY_, index++, subGroup);
	param->Register("RotateMaxSpeedRate", rotateMaxSpeedRate_, index++, subGroup);
	param->Register("RotateAccelTime", rotateAccelTime_, index++, subGroup);

	// 回り込む時にプレイヤーとの距離を保つ
	GetCommonData().keepDistance = true;

	// ロックオンをオンにした時の音
	lockOnInSH_ = AudioManager::GetInstance().GetHandleByName("LockOnCamera_In.mp3");
}

void FollowCameraState::Enter() {
	// ロックオン解除時は慣性をリセットして違和感なく戻す
	rotateVelocityX_ = 0.0f;
	rotateVelocityY_ = 0.0f;
	holdX_ = {};
	holdY_ = {};

	// Y軸の角度を初期値に戻す
	GetController()->GetRotateMove().y = std::clamp(followRotateY_, minRotateY_, maxRotateY_);
}

void FollowCameraState::Update(float dt60) {

	// カメラの切り替え処理
	if (GetController()->GetInputCommand()->IsCommandActive("CameraLockOn")) {
		GetCommonData().requestState = CameraState::kLockOn;
		// ロックオンをオンにした音
		AudioManager::GetInstance().Play(lockOnInSH_, 1.0f, false, "SE");
	}

	Vector2& rotateMove = GetController()->GetRotateMove();

	Vector3 idealTarget = GetController()->GetPlayerWorld()->GetWorldPosition();
	idealTarget.y += offsetY_;

	// 入力
	Vector2 input = {0.0f,0.0f};
	if (GetController()->GetInputCommand()->IsCommandActive("CameraMoveLeft")) {
		input.x += 1.0f;
	}

	if (GetController()->GetInputCommand()->IsCommandActive("CameraMoveRight")) {
		input.x -= 1.0f;
	}

	if (GetController()->GetInputCommand()->IsCommandActive("CameraMoveUp")) {
		input.y += 1.0f;
	}

	if (GetController()->GetInputCommand()->IsCommandActive("CameraMoveDown")) {
		input.y -= 1.0f;
	}

	// オプションの設定に応じて操作方向を反転する
	if (GetController()->IsInvertX()) {
		input.x = -input.x;
	}
	if (GetController()->IsInvertY()) {
		input.y = -input.y;
	}

	// 入力し続けた時間に応じて速くする
	float targetRotateSpeed = CalcHoldRotateSpeed(input.x, rotateSpeed_, holdX_);
	float targetRotateSpeedY = CalcHoldRotateSpeed(input.y, rotateSpeedY_, holdY_);

	// 入力を止めても慣性で滑らかに止まるよう、減衰させながら目標の回転速度へ近づける
	float currentDamping = std::powf(rotateDamping_, dt60);
	rotateVelocityX_ = rotateVelocityX_ * currentDamping + targetRotateSpeed * (1.0f - currentDamping);
	rotateMove.x += rotateVelocityX_ * FpsCounter::GetGameDeltaTime();

	rotateVelocityY_ = rotateVelocityY_ * currentDamping + targetRotateSpeedY * (1.0f - currentDamping);
	rotateMove.y += rotateVelocityY_ * FpsCounter::GetGameDeltaTime();

	// 水平から真上の手前までに制限する
	if (rotateMove.y <= minRotateY_ || rotateMove.y >= maxRotateY_) {
		rotateMove.y = std::clamp(rotateMove.y, minRotateY_, maxRotateY_);
		rotateVelocityY_ = 0.0f;
	}

	// 注視点を中心とした球面座標の、横と縦の角度と距離からカメラの位置を求める
	Vector3 idealPosition;
	float distance = distance_;
	idealPosition.x = idealTarget.x + distance * std::sinf(rotateMove.y) * std::sinf(rotateMove.x);
	idealPosition.y = idealTarget.y + distance * std::cosf(rotateMove.y);
	idealPosition.z = idealTarget.z + distance * std::sinf(rotateMove.y) * std::cosf(rotateMove.x);

	GetCommonData().idealTarget = idealTarget;
	GetCommonData().idealPosition = idealPosition;
	GetCommonData().targetFov = followFov_;
}

float FollowCameraState::CalcHoldRotateSpeed(float inputDir, float baseSpeed, HoldInput& hold) {
	// 入力が無い、または向きが変わったら最初から加速し直す
	if (inputDir == 0.0f || inputDir != hold.dir) {
		hold.time = 0.0f;
	}
	hold.dir = inputDir;
	if (inputDir == 0.0f) { return 0.0f; }

	hold.time += FpsCounter::GetGameDeltaTime();

	// 入力時間の割合に応じて、基本速度から最大速度まで上げる
	float t = (rotateAccelTime_ > 0.0f) ? std::clamp(hold.time / rotateAccelTime_, 0.0f, 1.0f) : 1.0f;
	float speedRate = Lerp(1.0f, rotateMaxSpeedRate_, t);
	return inputDir * baseSpeed * speedRate;
}

//======================================================================
// ロックオンカメラ
//======================================================================

LockOnCameraState::LockOnCameraState(CameraController* controller, GameEngine::DebugParameter* param) : CameraStateBase(controller) {
	std::string subGroup = "LockOn";
	int index = 0;
	param->Register("PositionLerpRate", GetCommonData().positionLerpRate, index++, subGroup);
	param->Register("TargetLerpRate", GetCommonData().targetLerpRate, index++, subGroup);
	param->Register("FovLerpRate", GetCommonData().fovLerpRate, index++, subGroup);
	param->Register("LockOnRotateRate", lockOnRotateRate_, index++, subGroup);
	param->Register("MinLockOnDistance", minLockOnDistance_, index++, subGroup);
	param->Register("LockOnPlayerOffsetY", lockOnPlayerOffsetY_, index++, subGroup);
	param->Register("LockOnTargetOffsetY", lockOnTargetOffsetY_, index++, subGroup);
	param->Register("LockOnNearFov", lockOnNearFov_, index++, subGroup);
	param->Register("LockOnFarFov", lockOnFarFov_, index++, subGroup);
	param->Register("LockOnFovMinDist", lockOnFovMinDist_, index++, subGroup);
	param->Register("LockOnFovMaxDist", lockOnFovMaxDist_, index++, subGroup);
	param->Register("PlayerViewMarginX", playerViewMarginX_, index++, subGroup);
	param->Register("PlayerViewMarginY", playerViewMarginY_, index++, subGroup);
	param->Register("PlayerViewRadius", playerViewRadius_, index++, subGroup);
	param->Register("MaxPullBackDistance", maxPullBackDistance_, index++, subGroup);

	// ロックオンをオフにした時の音
	lockOnOutSH_ = AudioManager::GetInstance().GetHandleByName("LockOnCamera_Out.mp3");
}

void LockOnCameraState::Update(float dt60) {

	// カメラの切り替え処理
	if (GetController()->GetInputCommand()->IsCommandActive("CameraLockOn")) {
		GetCommonData().requestState = CameraState::kFollow;
		// ロックオンをオフにした音
		AudioManager::GetInstance().Play(lockOnOutSH_, 1.0f, false, "SE");
	}

	Vector2& rotateMove = GetController()->GetRotateMove();

	Vector3 playerPos = GetController()->GetPlayerWorld()->transform_.translate;
	Vector3 enemyPos = GetController()->GetTargetWorld()->transform_.translate;

	// 両者が画面に収まるよう、中間地点を注視点にする
	Vector3 idealTarget = (playerPos + enemyPos) * 0.5f;
	idealTarget.y += lockOnPlayerOffsetY_;

	// ボスからプレイヤーへの水平方向を求める。高低差は別に保持する
	Vector3 dir = playerPos - enemyPos;
	float heightDiff = dir.y;
	dir.y = 0.0f;

	// 水平距離で正規化する。真上で重なっている時は0除算を避けて固定の方向を使う
	float dist = dir.Length();
	if (dist > 0.001f) {
		dir.x /= dist;
		dir.z /= dist;
	} else {
		dir = { 0.0f, 0.0f, 1.0f };
	}

	// 両者の距離に応じて視野角を変える
	float t = (dist - lockOnFovMinDist_) / (lockOnFovMaxDist_ - lockOnFovMinDist_);
	t = std::clamp(t, 0.0f, 1.0f);
	float targetFov = Lerp(lockOnNearFov_, lockOnFarFov_, t);

	// 両者が離れるほどカメラを遠ざける
	float currentDistance = minLockOnDistance_ + dist * 0.6f;

	// プレイヤーの背後からボスを見る角度へ、最短の回転方向で補間する
	float targetAngleX = std::atan2f(-dir.x, -dir.z);
	float angleDiff = Math::GetAngleDiff(rotateMove.x, targetAngleX);
	float actualAngleLerp = 1.0f - std::powf(1.0f - lockOnRotateRate_, dt60);
	rotateMove.x += angleDiff * actualAngleLerp;

	// 回転角度と距離から、注視点の後ろ側のカメラ位置を求める。高さは距離と高低差に応じて上げる
	Vector3 idealPosition;
	idealPosition.x = idealTarget.x - std::sinf(rotateMove.x) * currentDistance;
	idealPosition.z = idealTarget.z - std::cosf(rotateMove.x) * currentDistance;
	idealPosition.y = playerPos.y + lockOnTargetOffsetY_ + (dist * 0.1f) + (heightDiff * 1.0f);

	// プレイヤーが画面外に出ないように、カメラを視線方向の後ろへ下げる
	idealPosition = KeepPlayerInView(idealPosition, idealTarget, playerPos, targetFov);

	GetCommonData().idealTarget = idealTarget;
	GetCommonData().idealPosition = idealPosition;
	GetCommonData().targetFov = targetFov;
}

Vector3 LockOnCameraState::KeepPlayerInView(const Vector3& eye, const Vector3& target, const Vector3& playerPos, float fovY) const {
	// カメラの向きを求める
	Vector3 toTarget = target - eye;
	if (toTarget.LengthSquared() < 0.0001f) { return eye; }
	Vector3 forward = Vector3::Normalize(toTarget);
	Vector3 right = Vector3::Cross({ 0.0f,1.0f,0.0f }, forward);
	if (right.LengthSquared() < 0.0001f) { return eye; }
	right = Vector3::Normalize(right);
	Vector3 up = Vector3::Cross(forward, right);

	// プレイヤーをカメラ空間に変換
	Vector3 toPlayer = playerPos - eye;
	float x = std::fabs(toPlayer.Dot(right)) + playerViewRadius_;
	float y = std::fabs(toPlayer.Dot(up)) + playerViewRadius_;
	float z = toPlayer.Dot(forward);

	// 画面端から余白を取った範囲
	float tanHalfY = std::tanf(fovY * 0.5f) * playerViewMarginY_;
	float tanHalfX = std::tanf(fovY * 0.5f) * kRenderAspect * playerViewMarginX_;
	if (tanHalfX <= 0.0f || tanHalfY <= 0.0f) { return eye; }

	// 視線方向に沿って下げてもプレイヤーの横と縦の位置は変わらないので、範囲内に収まるのに必要な奥行きとの差だけ下げる
	float needZ = std::max(x / tanHalfX, y / tanHalfY);
	float pullBack = std::clamp(needZ - z, 0.0f, maxPullBackDistance_);

	return eye - forward * pullBack;
}

//=================================================================================
// 入りのムービーカメラ
//=================================================================================

EnterMovieCameraState::EnterMovieCameraState(CameraController* controller, GameEngine::DebugParameter* param) : CameraStateBase(controller) {
	std::string subGroup = "EnterMovie";
	int index = 0;
	param->Register("PositionLerpRate", GetCommonData().positionLerpRate, index++, subGroup);
	param->Register("TargetLerpRate", GetCommonData().targetLerpRate, index++, subGroup);
	param->Register("MovePosition", movePos_, index++, subGroup);
	param->Register("MoveOffsetY", moveOffsetY_, index++, subGroup);
	param->Register("WaitPosition", waitPos_, index++, subGroup);
	param->Register("MoveFov", moveFov_, index++, subGroup);
	param->Register("WaitFov", waitFov_, index++, subGroup);
	param->Register("MoveMaxTime", moveMaxTime_, index++, subGroup);
	param->Register("WaitMaxTime", waitMaxTime_, index++, subGroup);
}

void EnterMovieCameraState::Enter() {
	phase_ = Phase::kMove;
	timer_ = 0.0f;
}

void EnterMovieCameraState::Update(float /*dt60*/) {

	Vector3 enemyPos = GetController()->GetTargetWorld()->transform_.translate;
	GetCommonData().idealTarget = enemyPos;

	switch (phase_)
	{
	case EnterMovieCameraState::Phase::kMove:
		
		timer_ += FpsCounter::GetGameDeltaTime() / moveMaxTime_;

		GetCommonData().idealTarget.y += moveOffsetY_;
		GetCommonData().idealPosition = movePos_;
		GetCommonData().targetFov = moveFov_;

		if (timer_ >= 1.0f) {
			timer_ = 0.0f;
			phase_ = Phase::kWait;
		}
		break;


	case EnterMovieCameraState::Phase::kWait:
		timer_ += FpsCounter::GetGameDeltaTime() / waitMaxTime_;

		GetCommonData().idealPosition = waitPos_;
		GetCommonData().targetFov = waitFov_;

		if (timer_ >= 1.0f) {

		}
		break;
	}
}

//=================================================================================
// クリアのムービーカメラ
//=================================================================================

ClearMovieCameraState::ClearMovieCameraState(CameraController* controller, GameEngine::DebugParameter* param) : CameraStateBase(controller) {
	std::string subGroup = "ClearMovie";
	int index = 0;
	param->Register("PositionLerpRate", GetCommonData().positionLerpRate, index++, subGroup);
	param->Register("TargetLerpRate", GetCommonData().targetLerpRate, index++, subGroup);
	param->Register("Position", position_, index++, subGroup);
	param->Register("TargetOffsetY", targetOffsetY_, index++, subGroup);
	param->Register("Fov", fov_, index++, subGroup);

	// 画面が白で覆われている間に切り替えるので、補間せずに移動する
	GetCommonData().snapOnEnter = true;
}

void ClearMovieCameraState::Enter() {

}

void ClearMovieCameraState::Update(float /*dt60*/) {
	// 固定位置から撃破されたボスを映す
	Vector3 enemyPos = GetController()->GetTargetWorld()->transform_.translate;
	GetCommonData().idealTarget = enemyPos;
	GetCommonData().idealTarget.y += targetOffsetY_;
	GetCommonData().idealPosition = position_;
	GetCommonData().targetFov = fov_;
}

//================================================================================
// タイトルのカメラ
//================================================================================

TitleCameraState::TitleCameraState(CameraController* controller, GameEngine::DebugParameter* param) : CameraStateBase(controller) {
	std::string subGroup = "Title";
	int index = 0;
	param->Register("PositionLerpRate", GetCommonData().positionLerpRate, index++, subGroup);
	param->Register("TargetLerpRate", GetCommonData().targetLerpRate, index++, subGroup);
	param->Register("IdealTarget", GetCommonData().idealTarget, index++, subGroup);
	param->Register("IdealPosition", GetCommonData().idealPosition, index++, subGroup);
	param->Register("Fov", GetCommonData().targetFov, index++, subGroup);
}

void TitleCameraState::Enter() {

}

void TitleCameraState::Update(float /*dt60*/) {

}
