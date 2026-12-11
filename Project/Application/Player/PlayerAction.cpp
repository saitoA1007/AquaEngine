#include "pch.h"
#define NOMINMAX
#include "PlayerAction.h"
#include <algorithm>
#include "InputCommand.h"
#include "MyMath.h"
#include "FPSCounter.h"
#include "DebugParameter.h"
#include "EasingManager.h"
#include "LogManager.h"
#include "PlayerEffectManager.h"
#include "AudioManager.h"
using namespace GameEngine;

// ヘルパー関数
namespace {
	// SEを一回鳴らす
	void PlayPlayerSE(const uint32_t handle) {
		AudioManager::GetInstance().Play(handle, 1.0f, false, "SE");
	}
}

//=====================================================
// プレイヤーが受ける物理
//=====================================================

void PlayerStatus::OnInitialize() {
	currentHp_ = maxHp_;
}

void PlayerStatus::Reset() {
	ResetHp();

	// クールタイムを解除
	isCoolActive_ = false;
	timer_ = 0.0f;
}

void PlayerStatus::Update() {
	if (!isCoolActive_) { return; }

	timer_ += FpsCounter::GetGameDeltaTime() / coolTime_;

	if (timer_ >= 1.0f) {
		timer_ = 0.0f;
		isCoolActive_ = false;
	}
}

void PlayerStatus::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "Status";
	int index = 0;

	param->Register("MaxHp", maxHp_, index++, subGroup);
	param->Register("CoolTime", coolTime_, index++, subGroup);
	param->Register("BlinkInterval", blinkInterval_, index++, subGroup);
}

bool PlayerStatus::IsBlinkHidden() const {
	if (!isCoolActive_ || blinkInterval_ <= 0.0f) { return false; }

	// クールタイム開始からの経過時間
	float elapsed = timer_ * coolTime_;
	return static_cast<int32_t>(elapsed / blinkInterval_) % 2 == 1;
}

//=====================================================
// プレイヤーが受ける物理
//=====================================================

void PlayerPhysics::Update() {
	// 重力を適応
	GetCommonData()->velocity.y += kFallAcceleration_ * FpsCounter::GetGameDeltaTime();

	if (GetCommonData()->state == PlayerState::kJump) {
		if (GetCommonData()->velocity.y <= 12.0f) {
			if (GetCommonData()->animator_->GetCurrentType() != PlayerAnimationType::kAirMove) {
				// 空中アニメーション
				GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kAirMove, "AirMove", 0.1f);
			}
		}
	}
}

void PlayerPhysics::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "Physics";
	int index = 0;

	param->Register("FallAcceleration", kFallAcceleration_, index++, subGroup);
}

//======================================================
// プレイヤーの移動アクション
//======================================================

void PlayerMoveAction::ProcessInput() {

	bool isJump = GetCommonData()->state == PlayerState::kJump;

	Vector3 dir = { 0,0,0 };
	// XZの目標速度
	Vector3 desiredVelocityXZ = { 0,0,0 };

	// 移動の操作
	Vector2 stick = GetInputCommand()->GetLeftStick();
	if (stick.x != 0.0f || stick.y != 0.0f) {
		// パッドのスティックは傾けた向きをそのまま使い、360度の方向に移動する
		dir = cameraForwardXZ_ * -stick.y + cameraRightXZ_ * stick.x;
	} else {
		// キーボード、十字キーは8方向
		if (GetInputCommand()->IsCommandActive("MoveUp")) { dir -= cameraForwardXZ_; }
		if (GetInputCommand()->IsCommandActive("MoveDown")) { dir += cameraForwardXZ_; }
		if (GetInputCommand()->IsCommandActive("MoveLeft")) { dir -= cameraRightXZ_; }
		if (GetInputCommand()->IsCommandActive("MoveRight")) { dir += cameraRightXZ_; }
	}

	// 目標方向
	// 突進中、槍が地面に刺さっている間は向きを変えない
	if (GetCommonData()->state != PlayerState::kAttackRush && GetCommonData()->state != PlayerState::kAttackDownLand) {
		GetCommonData()->targetDir = dir;
	}

	if (GetCommonData()->state == PlayerState::kNone || GetCommonData()->state == PlayerState::kJump) {
		if (dir.x != 0.0f || dir.z != 0.0f) {
			dir.y = 0.0f;
			dir.Normalize();

			// 最大移動速度を受け取る
			const float maxSpeed = isJump ? kAirMaxMoveSpeed_ : kGroundMaxMoveSpeed_;
			// 目標速度を設定
			desiredVelocityXZ = dir * maxSpeed;
		}
	}

	// 加速,減速
	Vector3 target = { 0,0,0 };
	float deltaSpeed = 0.0f;
	if (desiredVelocityXZ.x == 0.0f && desiredVelocityXZ.z == 0.0f) {
		// 減速
		const float deceleration = isJump ? kAirDeceleration_ : kGroundDeceleration_;
		deltaSpeed = deceleration * FpsCounter::GetGameDeltaTime();
	} else {
		// 加速
		const float acceleration = isJump ? kAirAcceleration_ : kGroundAcceleration_;
		deltaSpeed = acceleration * FpsCounter::GetGameDeltaTime();
		target = desiredVelocityXZ;
	}

	// 適応
	GetCommonData()->velocity.x = MoveTowards(GetCommonData()->velocity.x, target.x, deltaSpeed);
	GetCommonData()->velocity.z = MoveTowards(GetCommonData()->velocity.z, target.z, deltaSpeed);
}

void PlayerMoveAction::UpdateCameraBasis(const Matrix4x4& cameraWorldMatrix) {
	// カメラからのZ軸
	Vector3 forward = {
	-cameraWorldMatrix.m[2][0],
	-cameraWorldMatrix.m[2][1],
	-cameraWorldMatrix.m[2][2]
	};
	forward.y = 0.0f;
	if (forward.x != 0.0f || forward.z != 0.0f) {
		forward.Normalize();
	}

	// カメラからのX軸
	Vector3 right = {
		cameraWorldMatrix.m[0][0],
		cameraWorldMatrix.m[0][1],
		cameraWorldMatrix.m[0][2]
	};
	right.y = 0.0f;
	if (right.x != 0.0f || right.z != 0.0f) {
		right.Normalize();
	}

	cameraForwardXZ_ = forward;
	cameraRightXZ_ = right;
}

float PlayerMoveAction::MoveTowards(float current, float target, float maxDelta) {
	const float diff = target - current;

	if (std::fabs(diff) <= maxDelta) {
		return target;
	}

	return current + (diff > 0.0f ? maxDelta : -maxDelta);
}

void PlayerMoveAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "Move";
	int index = 0;
	param->Register("GroundMaxMoveSpeed", kGroundMaxMoveSpeed_, index++, subGroup);
	param->Register("AirMaxMoveSpeed", kAirMaxMoveSpeed_, index++, subGroup);
	param->Register("GroundAcceleration", kGroundAcceleration_, index++, subGroup);
	param->Register("AirAcceleration", kAirAcceleration_, index++, subGroup);
	param->Register("GroundDeceleration", kGroundDeceleration_, index++, subGroup);
	param->Register("AirDeceleration", kAirDeceleration_, index++, subGroup);
}

//=======================================================
// プレイヤーの突進アクション
//=======================================================

void PlayerAttackRushAction::OnInitialize() {
	// 音を取得
	AudioManager& audio = AudioManager::GetInstance();
	rushChargeSH_ = audio.GetHandleByName("RushCharge.mp3");
	rushLv1SH_ = audio.GetHandleByName("Rush_lv1.mp3");
	rushLv2SH_ = audio.GetHandleByName("Rush_lv2.mp3");
	rushLv3SH_ = audio.GetHandleByName("Rush_lv3.mp3");
}

void PlayerAttackRushAction::Reset() {
	// チャージ中にリセットされた時に音が残らないように止める
	AudioManager::GetInstance().Stop(rushChargeSH_);
}

void PlayerAttackRushAction::ProcessInput() {
	// ため状態
	if (GetCommonData()->state == PlayerState::kNone) {
		if (GetInputCommand()->IsCommandActive("RushCharge")) {
			chargeTimer_ = 0.0f;
			// 溜め開始時はレベルをリセット
			rushChargeLevel_ = 0;
			// 現在の状態
			GetCommonData()->state = PlayerState::kCharging;
			// 溜めアニメーション
			GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kRushAttack, "突進_Prepare", kRushChargeMaxTime_, false);
			// チャージする音
			PlayPlayerSE(rushChargeSH_);
			Log("Player start charge");
		}
	}

	// 発射状態
	if (GetCommonData()->state == PlayerState::kCharging) {
		if (GetInputCommand()->IsCommandActive("RushStart")) {
			// 予備動作時間を溜め比率で決定
			float chargeRatio_ = std::clamp(chargeTimer_, 0.0f, 1.0f);
			// 溜め比率に応じてレベル決定
			if (chargeRatio_ < kRushChargeLevel2Ratio_) {
				rushChargeLevel_ = 1;
			} else if (chargeRatio_ < kRushChargeLevel3Ratio_) {
				rushChargeLevel_ = 2;
			} else {
				rushChargeLevel_ = 3;
			}
			rushTimer_ = 0.0f;
			coolTime_ = 0.0f;

			// 突進方向を決める
			Vector3 rushDirXZ = { GetCommonData()->targetDir.x, 0.0f, GetCommonData()->targetDir.z };
			if (rushDirXZ.x == 0.0f && rushDirXZ.z == 0.0f) { 
				rushDirXZ = { GetCommonData()->currentDir.x, 0.0f, GetCommonData()->currentDir.z }; 
			}
			rushDirection_ = (rushDirXZ.x == 0.0f && rushDirXZ.z == 0.0f) ? Vector3(0, 0, 1) : rushDirXZ.Normalize();

			float levelMultiplier = 1.0f;
			uint32_t rushSH = rushLv1SH_;
			switch (rushChargeLevel_) {
			case 1: levelMultiplier = kRushStrengthLevel1_; rushSH = rushLv1SH_; break;
			case 2: levelMultiplier = kRushStrengthLevel2_; rushSH = rushLv2SH_; break;
			case 3: levelMultiplier = kRushStrengthLevel3_; rushSH = rushLv3SH_; break;
			default: levelMultiplier = kRushStrengthLevel1_; rushSH = rushLv1SH_; break;
			}

			// チャージする音を止めて、溜めのレベルに応じた突進する音を鳴らす
			AudioManager::GetInstance().Stop(rushChargeSH_);
			PlayPlayerSE(rushSH);
			float rushSpeed = kRushMaxSpeed_ * levelMultiplier;
			Vector3 initVel = rushDirection_ * rushSpeed;
			GetCommonData()->velocity.x = initVel.x;
			GetCommonData()->velocity.z = initVel.z;
			// 現在の状態
			GetCommonData()->state = PlayerState::kAttackRush;
			// 突進アニメーション
			GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kRushAttack, "突進_Main", 0.2f, false);
			// 突進の強さに応じて縦長に拡縮する
			GetCommonData()->animator_->StartScaleAnimation(PlayerScaleAnimationType::kStretch, rushChargeLevel_);
			// チャージエフェクトを無効
			GetCommonData()->effectManager_->StartChargeEffect({}, {}, false);
			Log("Player start attackRush");
		}
	}
}

void PlayerAttackRushAction::Update() {

	// ため時間計測
	if (GetCommonData()->state == PlayerState::kCharging) {
		chargeTimer_ += FpsCounter::GetGameDeltaTime() / kRushChargeMaxTime_;

		// 予備動作時間を溜め比率で決定
		float chargeRatio_ = std::clamp(chargeTimer_, 0.0f, 1.0f);
		// 溜め比率に応じてレベル決定
		if (chargeRatio_ < kRushChargeLevel2Ratio_) {
			rushChargeLevel_ = 1;
		} else if (chargeRatio_ < kRushChargeLevel3Ratio_) {
			rushChargeLevel_ = 2;
		} else {
			rushChargeLevel_ = 3;
		}

		Vector4 color = {};
		switch (rushChargeLevel_) {
		case 1: color = { 0.88f,1.0f,0.0f,1.0f}; break;
		case 2: color = { 1.0f,0.6f,0.0f,1.0f }; break;
		case 3: color = { 1.0f,0.09f,0.0f,1.0f }; break;
		default: color = { 0.88f,1.0f,0.0f,1.0f }; break;
		}

		// チャージ演出
		GetCommonData()->effectManager_->StartChargeEffect(GetCommonData()->transform.translate, color, true);
	}

	// 突進
	if (GetCommonData()->state == PlayerState::kAttackRush) {
		rushTimer_ += FpsCounter::GetGameDeltaTime() / kRushMaxTime_;

		// 水平方向の速度がなくなったら通常状態に戻る
		Vector3 horizontalVelocity = { GetCommonData()->velocity.x, 0.0f, GetCommonData()->velocity.z };
		if (horizontalVelocity.Length() <= kRushStopSpeed_) {
			Log("Player stop attackRush");
			GetCommonData()->state = PlayerState::kNone;
			GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kWalk, "歩き");
		} else if (rushTimer_ >= 1.0f) {
			Log("Player end attackRush");
			GetCommonData()->state = PlayerState::kStiffness;
			GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kWalk, "歩き");
		}
	}

	// 突進硬直のクールタイム
	if (GetCommonData()->state == PlayerState::kStiffness) {
		coolTime_ += FpsCounter::GetGameDeltaTime() / kRushCooldownTime_;

		if (coolTime_ >= 1.0f) {
			GetCommonData()->state = PlayerState::kNone;
		}
	}

}

void PlayerAttackRushAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "AttackRush";
	int index = 0;
	param->Register("PreRushMaxTime", kPreRushMaxTime_, index++, subGroup);
	param->Register("RushMaxSpeed", kRushMaxSpeed_, index++, subGroup);
	param->Register("RushLockMaxTime", kRushLockMaxTime_, index++, subGroup);
	param->Register("RushChargeMaxTime", kRushChargeMaxTime_, index++, subGroup);

	param->Register("RushChargeLevel1Ratio", kRushChargeLevel1Ratio_, index++, subGroup);
	param->Register("RushChargeLevel2Ratio", kRushChargeLevel2Ratio_, index++, subGroup);
	param->Register("RushChargeLevel3Ratio", kRushChargeLevel3Ratio_, index++, subGroup);

	param->Register("RushCooldownTime", kRushCooldownTime_, index++, subGroup);

	param->Register("RushStrengthLevel1", kRushStrengthLevel1_, index++, subGroup);
	param->Register("RushStrengthLevel2", kRushStrengthLevel2_, index++, subGroup);
	param->Register("RushStrengthLevel3", kRushStrengthLevel3_, index++, subGroup);

	param->Register("RushMaxTime", kRushMaxTime_, index++, subGroup);
	param->Register("RushStopSpeed", kRushStopSpeed_, index++, subGroup);
}

//=======================================================
// プレイヤーの跳ね返りアクション
//=======================================================

void PlayerBounceAction::OnInitialize() {
	// 音を取得
	airMotionSH_ = AudioManager::GetInstance().GetHandleByName("airMotion.mp3");
	reflectSH_ = AudioManager::GetInstance().GetHandleByName("Reflect.mp3");
}

void PlayerBounceAction::Update() {
	if (!isBounceRising_) { return; }

	// 上昇が終わった、または別の状態に移ったら解除
	if (GetCommonData()->state != PlayerState::kJump || GetCommonData()->velocity.y <= 0.0f) {
		isBounceRising_ = false;
	}
}

void PlayerBounceAction::Reset() {
	isHitWall_ = false;
	isBounceRising_ = false;
}

void PlayerBounceAction::WallBounce(Vector3& pos, const Vector3& bounceDirection, const float& penetrationDepth, const float kRushMaxSpeed, bool canBounceUp) {

	// ラッシュ状態からの突進で、壁が存在していれば上に飛ぶ
	if (GetCommonData()->state == PlayerState::kAttackRush && canBounceUp) {

		// ヒットフラグを有効
		isHitWall_ = true;

		// 跳ね返りアニメーション
		GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kRushAttack, "突進_End", 1.0f, false);

		//currentBounceLockTime_ = kWallBounceLockTime_;

		Vector3 prevHoriz = { GetCommonData()->velocity.x, 0.0f, GetCommonData()->velocity.z };
		float prevSpeed = prevHoriz.Length();
		// 速度比を計算
		float speedRatio = 0.0f;
		if (kRushMaxSpeed > 0.00001f) {
			speedRatio = std::clamp(prevSpeed / kRushMaxSpeed, 0.0f, 1.0f);
		}
		// 跳ね返りで速度が変わる前の速さの割合を保存する
		hitSpeedRatio_ = speedRatio;
		// 高さ倍率を決定
		float heightMultiplier = Lerp(kWallBounceMinSpeedFactor_, kWallBounceMaxSpeedFactor_, speedRatio);

		// 水平方向の反発速度は従来通り
		GetCommonData()->velocity = bounceDirection * (kWallBounceAwaySpeed_ * kWallBounceReflectFactor_);
		// 上方向速度は強さと速度倍率に応じて変化
		GetCommonData()->velocity.y = kWallBounceUpSpeed_ * kWallBounceReflectFactor_ * heightMultiplier;

		GetCommonData()->state = PlayerState::kJump;

		// 上昇中はダメージを受けない
		isBounceRising_ = true;

		// 壁に当たった音
		PlayPlayerSE(reflectSH_);
		// 空中の移動音
		PlayPlayerSE(airMotionSH_);
	} else {

		// 壁に衝突していたら押し戻す
		Vector3 dirXZ = { bounceDirection.x, 0.0f, bounceDirection.z };
		if (dirXZ.x != 0.0f || dirXZ.z != 0.0f) { dirXZ.Normalize(); }
		float depth = std::max(penetrationDepth, 0.0f);
		Vector3 correction = { dirXZ.x * depth, 0.0f, dirXZ.z * depth };
		pos.x += correction.x;
		pos.z += correction.z;

		// 速度と方向を変更する
		Vector3 velocityXZ = { GetCommonData()->velocity.x, 0.0f, GetCommonData()->velocity.z };
		float dot = velocityXZ.Dot(dirXZ);
		if (dot < 0.0f) {
			Vector3 reflected = {
				velocityXZ.x - 2.0f * dot * dirXZ.x,
				0.0f,
				velocityXZ.z - 2.0f * dot * dirXZ.z
			};
			GetCommonData()->velocity.x = reflected.x * kWallHitReflectFactor_;
			GetCommonData()->velocity.z = reflected.z * kWallHitReflectFactor_;
			Vector3 newDir = { reflected.x, 0.0f, reflected.z };
			float len = newDir.Length();
			if (len > 0.00001f) {
				GetCommonData()->targetDir = Vector3::Normalize(newDir);
			}
		}
	}
}

void PlayerBounceAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "Bounce";
	int index = 0;
	param->Register("WallBounceUpSpeed", kWallBounceUpSpeed_, index++, subGroup);
	param->Register("WallBounceAwaySpeed", kWallBounceAwaySpeed_, index++, subGroup);
	param->Register("WallBounceLockTime", kWallBounceLockTime_, index++, subGroup);

	param->Register("WallBounceMinSpeedFactor", kWallBounceMinSpeedFactor_, index++, subGroup);
	param->Register("WallBounceMaxSpeedFactor", kWallBounceMaxSpeedFactor_, index++, subGroup);

	param->Register("WallBounceReflectFactor", kWallBounceReflectFactor_, index++, subGroup);
	param->Register("WallHitReflectFactor", kWallHitReflectFactor_, index++, subGroup);
}

//=======================================================
// プレイヤーの急降下攻撃アクション
//=======================================================

void PlayerAttackDownAction::OnInitialize() {
	// 音を取得
	airMotionSH_ = AudioManager::GetInstance().GetHandleByName("airMotion.mp3");
}

void PlayerAttackDownAction::ProcessInput() {

	if (GetCommonData()->state == PlayerState::kJump) {
		if (GetInputCommand()->IsCommandActive("AttackDown")) {
			GetCommonData()->velocity.x = 0.0f;
			GetCommonData()->velocity.z = 0.0f;
			attackDownPower_ = 0.0f;
			// 準備状態に入る
			isAttackDownPrepping_ = true;
			attackDownPrepareTimer_ = 0.0f;

			// 攻撃力計算
			float fallDistance = GetCommonData()->transform.translate.y;
			if (fallDistance < 0.0f) fallDistance = 0.0f;
			float ratio = 0.0f;
			if (kAttackDownDistanceToMax_ > 0.00001f) {
				ratio = std::clamp(fallDistance / kAttackDownDistanceToMax_, 0.0f, 1.0f);
			}
			attackDownPower_ = Lerp(kAttackDownMinPower_, kAttackDownMaxPower_, ratio);

			GetCommonData()->state = PlayerState::kAttackDown;

			// 空中の移動音を止める
			AudioManager::GetInstance().Stop(airMotionSH_);

			// 落下攻撃アニメーション
			GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kDownAttack, "DownAttack_Prepare", 1.0f, false);

			Log("Player start attackDown");
		}
	}
}

void PlayerAttackDownAction::Update() {

	if (GetCommonData()->state == PlayerState::kAttackDown) {

		if (isAttackDownPrepping_) {

			attackDownPrepareTimer_ += FpsCounter::GetGameDeltaTime() / kAttackPreDownTime_;

			GetCommonData()->velocity.y += kAttackDownPrepareRise_ * FpsCounter::GetGameDeltaTime();

			if (attackDownPrepareTimer_ >= 1.0f) {
				isAttackDownPrepping_ = false;
				// 落下中は攻撃の強さに応じて縦長にする
				GetCommonData()->animator_->StartScaleAnimation(PlayerScaleAnimationType::kFallStretch, GetPowerLevel());
			}

		} else {
			// 下への加速度
			GetCommonData()->velocity.y += kAttackDownAcceleration_ * FpsCounter::GetGameDeltaTime();

			// 落下エフェクトを再生
			GetCommonData()->effectManager_->StartDownAttackEffect(GetCommonData()->transform.translate, true);
		}
	} else {
		// 槍が地面に刺さっている間は落下攻撃のポーズのまま止まり、時間が経ったら通常に戻る
		if (GetCommonData()->state == PlayerState::kAttackDownLand) {
			landStuckTimer_ += FpsCounter::GetGameDeltaTime();
			if (landStuckTimer_ >= kAttackDownLandStuckTime_) {
				GetCommonData()->state = PlayerState::kNone;
				GetCommonData()->animator_->StartAnimation(PlayerAnimationType::kWalk, "歩き");
			}
		}

		// 落下エフェクトの停止
		GetCommonData()->effectManager_->StartDownAttackEffect({}, false);

		// 着地以外で落下攻撃が終わった時に縦長のまま残らないように戻す
		if (GetCommonData()->animator_->GetScaleAnimationType() == PlayerScaleAnimationType::kFallStretch) {
			GetCommonData()->animator_->StopScaleAnimation();
		}
	}
}

void PlayerAttackDownAction::StartLandStuck() {
	// 刺さっている間は動かない
	GetCommonData()->velocity.x = 0.0f;
	GetCommonData()->velocity.z = 0.0f;
	// 向きを固定する
	GetCommonData()->targetDir = { 0.0f,0.0f,0.0f };
	landStuckTimer_ = 0.0f;
	// アニメーションは切り替えず、落下攻撃のポーズのままにする
	GetCommonData()->state = PlayerState::kAttackDownLand;
}

void PlayerAttackDownAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "AttackDown";
	int index = 0;

	param->Register("AttackPreDownTime", kAttackPreDownTime_, index++, subGroup);
	param->Register("AttackDownMaxSpeed", kAttackDownMaxSpeed_, index++, subGroup);
	param->Register("AttackDownMinPower", kAttackDownMinPower_, index++, subGroup);
	param->Register("AttackDownMaxPower", kAttackDownMaxPower_, index++, subGroup);
	param->Register("AttackDownDistanceToMax", kAttackDownDistanceToMax_, index++, subGroup);
	param->Register("AttackDownPrepareRise", kAttackDownPrepareRise_, index++, subGroup);
	param->Register("AttackDownAcceleration", kAttackDownAcceleration_, index++, subGroup);
	param->Register("AttackDownLandStuckTime", kAttackDownLandStuckTime_, index++, subGroup);
}