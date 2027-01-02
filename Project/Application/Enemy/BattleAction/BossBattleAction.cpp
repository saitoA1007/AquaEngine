#include "pch.h"
#include "BossBattleAction.h"
#include "FpsCounter.h"
#include "MyMath.h"
#include "EasingManager.h"
#include "RandomGenerator.h"
#include "Application/Enemy/BossAnimator.h"
#include "DebugParameter.h"
#include "Application/Enemy/BossRangedAttackManager.h"
#include "AudioManager.h"
using namespace GameEngine;

namespace {
	// 突進前の回り込みで、外側に膨らみ始める時間と戻り始める時間の割合
	constexpr float kSwellStart = 0.4f;
	constexpr float kSwellEnd = 0.8f;

	// 突進で地面まで降り終わる時間と、最後の高さに動き始める時間の割合
	constexpr float kRushDescendEnd = 0.3f;
	constexpr float kRushLastMoveStart = 0.7f;

	// 横断移動と回転移動で、進む方向に向き終わる時間と、中心に向き始める時間の割合
	constexpr float kTurnInEnd = 0.2f;
	constexpr float kTurnOutStart = 0.8f;

	// 回転移動で1回上下する間に進む距離
	constexpr float kUpDownIntervalRatio = 0.5f;

	// startからendまでの区間を0～1に変換する
	float SectionRate(float t, float start, float end) {
		return (t - start) / (end - start);
	}

	// SEを一回鳴らす
	void PlayBossSE(const uint32_t handle) {
		AudioManager::GetInstance().Play(handle, 1.0f, false, "SE");
	}

	// 角度からXZ平面上の位置を求める
	Vector3 GetXZFromAngle(float angle, float radius, float posY) {
		return  Vector3(std::cosf(angle) * radius, posY, std::sinf(angle) * radius);
	}

	// ベクトルをXZ平面上で回転させる
	Vector3 RotateVectorXZ(Vector3 dir, float angle) {
		// Y軸周りの2次元回転を適用する
		float cos = std::cosf(angle);
		float sin = std::sinf(angle);
		return Vector3(dir.x * cos - dir.z * sin, 0.0f, dir.x * sin + dir.z * cos);
	}
}

//=============================================================
// 突進攻撃
//=============================================================

BossRushAttackAction::BossRushAttackAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {
	rushSH_ = AudioManager::GetInstance().GetHandleByName("Rush.mp3");
}

void BossRushAttackAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;
	state_ = State::kMove;

	Vector3 myDir = GetCommonData().transform.translate;
	myDir.y = 0.0f;
	myDir.Normalize();
	// 最初の角度
	startAngle_ = std::atan2f(myDir.z, myDir.x);

	// ステージ中心を挟んでプレイヤーの反対側を突進の開始位置にする
	Vector3 playerDir = *GetCommonData().playerPos;
	playerDir.y = 0.0f;
	playerDir.Normalize();
	playerDir = playerDir * -1.0f;
	// 最短の回転方向になるよう、現在の角度との差を求める
	float tmpEndAngle = std::atan2f(playerDir.z, playerDir.x);
	float diffAngle = Math::GetAngleDiff(startAngle_, tmpEndAngle);
	// 最後の角度
	endAngle_ = startAngle_ + diffAngle;
	angle_ = startAngle_;

	// 回り込む距離(円弧の長さ)から移動時間を求める
	float moveDistance = std::fabs(diffAngle) * GetCommonData().stageRadius;
	rotateMoveMaxTime_ = std::max(moveDistance / rotateMoveSpeed_, rotateMoveMinTime_);

	// 突進の位置を取得
	startRushPos_ = playerDir * GetCommonData().stageRadius;
	startRushPos_.y = GetCommonData().baseHeight;
	endRushPos_ = myDir * GetCommonData().stageRadius;
	endRushPos_.y = GetCommonData().baseHeight;

	GetCommonData().animator->StartAnimation(BossAnimationType::kRush, "Rush_End", rushMaxTime_, false);
}

void BossRushAttackAction::Update() {

	switch (state_)
	{
	case BossRushAttackAction::State::kMove:
		RotateMove();
		break;


	case BossRushAttackAction::State::kRush:
		RushAttack();
		break;
	}
}

void BossRushAttackAction::Exit() {
	// 途中で中断された場合も突進エフェクトを無効化する
	GetCommonData().rangedAttackManager->SetRush(GetCommonData().transform.translate, { 0.0f,0.0f,1.0f }, false);
}

void BossRushAttackAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "RushAttack";
	int index = 0;

	param->Register("RotateMoveSpeed", rotateMoveSpeed_, index++, subGroup);
	param->Register("RotateMoveMinTime", rotateMoveMinTime_, index++, subGroup);
	param->Register("RushMaxTime", rushMaxTime_, index++, subGroup);
	param->Register("RushDistanceRatio", rushDistanceRatio_, index++, subGroup);
	param->Register("SwellRadius", swellRadius_, index++, subGroup);
	param->Register("RotateMoveTilt", rotateMoveTilt_, index++, subGroup);
	param->Register("RushEffectOffset", rushEffectOffset_, index++, subGroup);
	param->Register("RushLimitAngle", rushLimitAngle_, index++, subGroup);
	param->Register("RushEndPosY", rushEndPosY_, index++, subGroup);
}

void BossRushAttackAction::RotateMove() {
	timer_ += FpsCounter::GetGameDeltaTime() / rotateMoveMaxTime_;

	// 角度補間
	float preAngle = angle_;
	angle_ = Lerp(startAngle_, endAngle_, timer_);

	// 移動の前半で外側へ膨らませ、後半で元の半径に戻す
	float r = 0.0f;
	if (timer_ >= kSwellStart && timer_ < kSwellEnd) {
		float localT = SectionRate(timer_, kSwellStart, kSwellEnd);
		r = Lerp(0.0f, swellRadius_, localT);
	} else if (timer_ >= kSwellEnd) {
		float localT = SectionRate(timer_, kSwellEnd, 1.0f);
		r = Lerp(swellRadius_, 0.0f, localT);
	}

	// 膨らむような円の軌跡
	float radius = GetCommonData().stageRadius + r;

	// 回転移動
	GetCommonData().transform.translate = GetXZFromAngle(angle_, radius, GetCommonData().baseHeight);
	
	// 回転
	GetCommonData().transform.rotate.z = rotateMoveTilt_;
	Vector3 prePos = GetXZFromAngle(preAngle, radius, GetCommonData().baseHeight);
	Vector3 dir = GetCommonData().transform.translate - prePos;
	dir.Normalize();
	GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

	// 突進エフェクト
	GetCommonData().rangedAttackManager->SetRush(GetCommonData().transform.translate + (dir * rushEffectOffset_), dir, true);

	if (timer_ >= 1.0f) {
		state_ = State::kRush;
		timer_ = 0.0f;

		// 突進の音
		PlayBossSE(rushSH_);

		// プレイヤーの位置から突進する位置を求める
		Vector3 targetDir = *GetCommonData().playerPos - GetCommonData().transform.translate;
		targetDir.y = 0.0f;
		targetDir.Normalize();

		// ボスのステージの中心方向へのベクトル
		Vector3 myDir = GetCommonData().transform.translate * -1.0f;
		myDir.y = 0.0f;
		myDir.Normalize();

		float myAngle = std::atan2f(myDir.z, myDir.x);
		float targetAngle = std::atan2f(targetDir.z, targetDir.x);
		// 現在の方向と突進する方向の差を求める
		float diffAngle = Math::GetAngleDiff(myAngle, targetAngle);

		// 角度差を範囲に制限する
		if (diffAngle > rushLimitAngle_) {
			diffAngle = rushLimitAngle_;
		} else if(diffAngle < -rushLimitAngle_) {
			diffAngle = -rushLimitAngle_;
		}

		// 突進する方向を求める
		float rushAngle = myAngle + diffAngle;
		targetDir = Vector3(std::cosf(rushAngle), 0.0f, std::sinf(rushAngle));

		// 突進する位置を求める
		// 突進方向にステージの端まで進む距離を、円の弦の長さとして求める
		float rushDistance = GetCommonData().stageRadius * 2.0f * std::cosf(diffAngle);
		rushDistance *= rushDistanceRatio_;
		endRushPos_ = GetCommonData().transform.translate + targetDir * rushDistance;
		endRushPos_.y = rushEndPosY_;

		// アニメーション
		GetCommonData().animator->StartAnimation(BossAnimationType::kRush, "Rush_End", rushMaxTime_, false);
	}
}

void BossRushAttackAction::RushAttack() {
	timer_ += FpsCounter::GetGameDeltaTime() / rushMaxTime_;

	// 移動
	GetCommonData().transform.translate = Lerp(startRushPos_, endRushPos_,timer_,EaseType::kEaseOutQuad);

	// 高さ
	if (timer_ <= kRushDescendEnd) {
		float localT = SectionRate(timer_, 0.0f, kRushDescendEnd);
		GetCommonData().transform.translate.y = Lerp(startRushPos_.y, 0.0f, localT,EaseType::kEaseOutQuad);
	} else if (timer_ >= kRushLastMoveStart) {
		float localT = SectionRate(timer_, kRushLastMoveStart, 1.0f);
		GetCommonData().transform.translate.y = Lerp(0.0f, endRushPos_.y, localT,EaseType::kEaseInQuad);
	}

	// 回転
	Vector3 dir = endRushPos_ - startRushPos_;
	dir.Normalize();
	GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);
	GetCommonData().transform.rotate.z = 0.0f;

	// 突進エフェクト
	GetCommonData().rangedAttackManager->SetRush(GetCommonData().transform.translate + (dir * rushEffectOffset_), dir, true);

	if (timer_ >= 1.0f) {
		SetFinished(true);
		GetCommonData().requestState = BossBattleState::kResetMove;

		// 突進エフェクトの無効化
		GetCommonData().rangedAttackManager->SetRush(GetCommonData().transform.translate, dir, false);
	}
}

//===============================================================
// 待機
//===============================================================

BossWaitAction::BossWaitAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {

}

void BossWaitAction::Enter() {
	timer_ = 0.0f;
	SetFinished(false);

	GetCommonData().animator->StartAnimation(BossAnimationType::kMove, "基本移動");
}

void BossWaitAction::Update() {
	timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;

	if (timer_ >= 1.0f) {
		SetFinished(true);
	}
}

void BossWaitAction::Exit() {

}

void BossWaitAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "Wait";
	int index = 0;

	param->Register("MaxTime", maxTime_, index++, subGroup);
}

//===============================================================
// 横断移動
//===============================================================

BossCrossMoveAction::BossCrossMoveAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {

}

void BossCrossMoveAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;
	// 開始位置
	startPos_ = GetCommonData().transform.translate;
	Vector3 startDir = startPos_;
	startDir.y = 0.0f;
	startDir.Normalize();

	float angle = RandomGenerator::Get(-crossAngleRange_, crossAngleRange_);
	Vector3 dir = RotateVectorXZ(startDir, angle);
	// 反転
	dir *= -1.0f;

	// 終盤の位置を取得
	endPos_ = dir * (GetCommonData().stageRadius * crossEndRatio_);

	// 現在の向いている方向を求める
	startCurrentRotDir_ = Math::YawToDirection(GetCommonData().transform.rotate.y);
	startCurrentRotDir_.Normalize();
	// 最初の内の最後に向く方向
	endRotDir_ = Vector3::Normalize(endPos_);

	// 最終的に向く方向
	finalRotDir_ = endRotDir_ * -1.0f;

	GetCommonData().animator->StartAnimation(BossAnimationType::kMove, "基本移動");
}

void BossCrossMoveAction::Update() {

	timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;
	timer_ = std::min(timer_, 1.0f);

	// 縦移動
	float posY = 0.0f;
	float totalCycle = timer_ * upDownCount_;
	float localTimer = std::fmodf(totalCycle, 1.0f);
	if (localTimer <= 0.5f) {
		float t = localTimer / 0.5f;
		posY = Lerp(0.0f, maxMoveHeight_, t, EaseType::kEaseInOutQuad);
	} else {
		float t = (localTimer - 0.5f) / 0.5f;
		posY = Lerp(maxMoveHeight_, 0.0f, t, EaseType::kEaseInOutQuad);
	}

	// 移動
	Vector3 pos = Lerp(startPos_, endPos_, timer_, EaseType::kEaseInOutQuad);
	GetCommonData().transform.translate = pos;
	GetCommonData().transform.translate.y = GetCommonData().baseHeight;
	GetCommonData().transform.translate.y += posY;

	/// 回転
	Vector3 dir = { 0,0,1 };

	// 回転の処理
	if (timer_ <= kTurnInEnd) {
		float localT = SectionRate(timer_, 0.0f, kTurnInEnd);
		// 回転
		dir = Slerp(startCurrentRotDir_, endRotDir_, localT, EaseType::kEaseInQuad);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);
	} else if (timer_ >= kTurnOutStart) {

		float localT = SectionRate(timer_, kTurnOutStart, 1.0f);
		// 回転
		dir = Slerp(endRotDir_, finalRotDir_, localT, EaseType::kEaseOutQuad);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);
	}
	
	if (timer_ >= 1.0f) {
		SetFinished(true);
	}
}

void BossCrossMoveAction::Exit() {
}

void BossCrossMoveAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "CrossMove";
	int index = 0;

	param->Register("CrossEndRatio", crossEndRatio_, index++, subGroup);
	param->Register("MaxMoveHeight", maxMoveHeight_, index++, subGroup);
	param->Register("UpDownCount", upDownCount_, index++, subGroup);
	param->Register("MaxTime", maxTime_, index++, subGroup);
	param->Register("CrossAngleRange", crossAngleRange_, index++, subGroup);
}

//===============================================================
// 回転移動
//===============================================================

RotateMoveAction::RotateMoveAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {

}

void RotateMoveAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;
	
	Vector3 myDir = GetCommonData().transform.translate;
	myDir.y = 0.0f;
	myDir.Normalize();
	// 最初の角度
	startAngle_ = std::atan2f(myDir.z, myDir.x);

	// 回転する方向を求める
	float rotOffset = 0.0f;
	if (RandomGenerator::Get(0, 1) == 0) {
		rotOffset = rotateMoveAngle_;
	} else {
		rotOffset = -rotateMoveAngle_;
	}

	// 反対側の角度を求める
	endAngle_ = startAngle_ + rotOffset;

	// 上下移動する回数を求める
	float radius = GetCommonData().stageRadius + offsetStageRadius_;
	Vector3 endPos = GetXZFromAngle(endAngle_, radius, GetCommonData().baseHeight);
	float angleDiff = std::fabs(endPos.Length());
	cycleCount_ = angleDiff / (GetCommonData().stageRadius * kUpDownIntervalRatio);

	// 最初の回転するための角度を求める
	startCurrentRotDir_ = GetCommonData().transform.translate;
	startCurrentRotDir_.y = 0.0f;
	startCurrentRotDir_.Normalize();
	// 最初の内の最後に向く方向
	float angle = Lerp(startAngle_, endAngle_, kTurnInEnd);
	Vector3 prePos = GetXZFromAngle(angle, radius, GetCommonData().baseHeight);
	endRotDir_ = Vector3::Normalize(prePos - GetCommonData().transform.translate);
	// 最終的に向く方向
	angle = Lerp(startAngle_, endAngle_, 1.0f);
	prePos = GetXZFromAngle(angle, radius, GetCommonData().baseHeight);
	finalRotDir_ = Vector3::Normalize(prePos * -1.0f);

	GetCommonData().animator->StartAnimation(BossAnimationType::kMove, "基本移動");
}

void RotateMoveAction::Update() {
	timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;
	timer_ = std::min(timer_, 1.0f);

	// 角度補間
	float preAngle = angle_;
	angle_ = Lerp(startAngle_, endAngle_, timer_);

	// 半径を取得
	float radius = GetCommonData().stageRadius + offsetStageRadius_;

	// 縦移動
	float posY = 0.0f;
	float totalCycle = timer_ * cycleCount_;
	float localTimer = std::fmodf(totalCycle, 1.0f);

	// 1周期の前半で上昇、後半で下降させる
	if (localTimer <= 0.5f) {
		float t = localTimer / 0.5f;
		posY = Lerp(0.0f, maxMoveHeight_, t, EaseType::kEaseInOutQuad);
	} else {
		float t = (localTimer - 0.5f) / 0.5f;
		posY = Lerp(maxMoveHeight_, 0.0f, t, EaseType::kEaseInOutQuad);
	}

	// 回転移動
	GetCommonData().transform.translate = GetXZFromAngle(angle_, radius, GetCommonData().baseHeight);
	GetCommonData().transform.translate.y += posY;

	/// 回転
	Vector3 dir = { 0,0,1 };

	// 回転の処理
	if (timer_ <= kTurnInEnd) {
		float localT = SectionRate(timer_, 0.0f, kTurnInEnd);

		// 回転
		dir = Slerp(startCurrentRotDir_, endRotDir_, localT, EaseType::kEaseInQuad);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

	} else if (timer_ <= kTurnOutStart) {
		// 回転
		Vector3 prePos = GetXZFromAngle(preAngle, radius, GetCommonData().baseHeight);
		dir = GetCommonData().transform.translate - prePos;
		dir.Normalize();
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);
		// 保存
		startCurrentRotDir_ = dir;
	} else {
		float localT = SectionRate(timer_, kTurnOutStart, 1.0f);
		// 回転
		dir = Slerp(startCurrentRotDir_, finalRotDir_, localT, EaseType::kEaseOutQuad);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);
	}

	if (timer_ >= 1.0f) {
		SetFinished(true);
	}
}

void RotateMoveAction::Exit() {
}

void RotateMoveAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "RotateMove";
	int index = 0;

	param->Register("OffsetStageRadius", offsetStageRadius_, index++, subGroup);
	param->Register("MaxTime", maxTime_, index++, subGroup);
	param->Register("MaxMoveHeight", maxMoveHeight_, index++, subGroup);
	param->Register("RotateMoveAngle", rotateMoveAngle_, index++, subGroup);
}

//==========================================================================
// 氷柱攻撃
//==========================================================================

IceFallAttackAction::IceFallAttackAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {
	screamSH_ = AudioManager::GetInstance().GetHandleByName("Scream.mp3");
}

void IceFallAttackAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;

	// 叫びモージョンに以降
	GetCommonData().animator->StartAnimation(BossAnimationType::kScream, "Scream", maxTime_, false);

	// 半径を求める
	float radius = GetCommonData().stageRadius * rangeRadiusRatio_;

	// 叫ぶ音
	PlayBossSE(screamSH_);

	// 氷柱攻撃
	GetCommonData().rangedAttackManager->StartIceFall(radius, minDistance_, iceFallNum_, iceFallMaxNum_, maxIter_);
}

void IceFallAttackAction::Update() {
	timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;


	if (timer_ >= 1.0f) {
		SetFinished(true);
	}
}

void IceFallAttackAction::Exit() {

}

void IceFallAttackAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "IceFallAttack";
	int index = 0;

	param->Register("MaxTime", maxTime_, index++, subGroup);
	param->Register("RangeRadiusRatio", rangeRadiusRatio_, index++, subGroup);
	param->Register("MinDistance", minDistance_, index++, subGroup);
	param->Register("IceFallNum", iceFallNum_, index++, subGroup);
	param->Register("IceFallMaxNum", iceFallMaxNum_, index++, subGroup);
	param->Register("MaxIter", maxIter_, index++, subGroup);
}

//==========================================================================
// 風攻撃
//==========================================================================

WindAttackAction::WindAttackAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {
	iceBreathSH_ = AudioManager::GetInstance().GetHandleByName("IceBreath.mp3");
}

void WindAttackAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;
	state_ = State::kIn;

	// 現在の方向を求める
	startCurrentRotDir_ = GetCommonData().transform.translate;
	startCurrentRotDir_.y = 0.0f;
	startCurrentRotDir_.Normalize();
	startCurrentRotDir_ *= -1.0f;

	// 現在の向きを中心に、左右へ振った向きを風の開始と終了の向きにする
	startRotDir_ = RotateVectorXZ(startCurrentRotDir_, windSwingAngle_);
	endRotDir_ = RotateVectorXZ(startCurrentRotDir_, -windSwingAngle_);

	GetCommonData().animator->StartAnimation(BossAnimationType::kBreath, "IceBreath_Prepare", inMaxTime_,false);
}

void WindAttackAction::Update() {

	switch (state_)
	{
	case WindAttackAction::State::kIn: {
		timer_ += FpsCounter::GetGameDeltaTime() / inMaxTime_;

		// 回転
		Vector3 dir = Slerp(startCurrentRotDir_, startRotDir_, timer_);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

		if (timer_ >= 1.0f) {
			state_ = State::kMain;
			timer_ = 0.0f;

			GetCommonData().animator->StartAnimation(BossAnimationType::kBreath, "IceBreath_Main", mainMaxTime_, false);

			// 風攻撃を開始
			Vector3 startDir = startRotDir_;
			startDir.y = windDirY_;
			startDir.Normalize();
			Vector3 endDir = endRotDir_;
			endDir.y = windDirY_;
			endDir.Normalize();
			// 風の演出
			GetCommonData().rangedAttackManager->StartWind(GetCommonData().transform.translate, startDir, endDir, mainMaxTime_);
			// 風攻撃の音
			PlayBossSE(iceBreathSH_);
		}
		break;
	}

	case WindAttackAction::State::kMain: {
		timer_ += FpsCounter::GetGameDeltaTime() / mainMaxTime_;

		// 回転
		Vector3 dir = Slerp(startRotDir_, endRotDir_, timer_);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

		if (timer_ >= 1.0f) {
			state_ = State::kOut;
			timer_ = 0.0f;
			GetCommonData().animator->StartAnimation(BossAnimationType::kMove, "基本移動");
		}
		break;
	}


	case WindAttackAction::State::kOut: {
		timer_ += FpsCounter::GetGameDeltaTime() / outMaxTime_;

		// 回転
		Vector3 dir = Slerp(endRotDir_, startCurrentRotDir_, timer_);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

		if (timer_ >= 1.0f) {
			SetFinished(true);
		}
		break;
	}
	}
}

void WindAttackAction::Exit() {

}

void WindAttackAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "WindAttack";
	int index = 0;
	
	param->Register("InMaxTime", inMaxTime_, index++, subGroup);
	param->Register("MainMaxTime", mainMaxTime_, index++, subGroup);
	param->Register("OutMaxTime", outMaxTime_, index++, subGroup);
	param->Register("WindDirY", windDirY_, index++, subGroup);
	param->Register("WindSwingAngle", windSwingAngle_, index++, subGroup);
}

//================================================================================
// 位置と方向をリセット
//================================================================================

ResetAction::ResetAction(BossBattleStateCommonData& commonData) : BossBattleActionBase(commonData) {

}

void ResetAction::Enter() {
	SetFinished(false);
	timer_ = 0.0f;
	state_ = State::kIn;

	// 最初の位置を求める
	startPos_ = GetCommonData().transform.translate;

	// ステージの中心からのベクトルを求める
	Vector3 dir = GetCommonData().transform.translate;
	if (GetCommonData().transform.translate.x == 0.0f && GetCommonData().transform.translate.z == 0.0f) {
		dir = { 0.0f,0.0f,1.0f };
	}

	// 移動時間を求める
	moveMaxTime_ = dir.Length() / moveSpeed_;

	// ベクトルを正規化
	dir.y = 0.0f;
	dir.Normalize();

	// 最後の位置を求める
	endPos_ = dir * (GetCommonData().stageRadius * resetRadiusRatio_);
	endPos_.y = GetCommonData().baseHeight;

	// 現在の向いている方向を求める
	inStartRotDir_ = Math::YawToDirection(GetCommonData().transform.rotate.y);

	// 進む方向を求める
	inEndRotDir_ = endPos_ - startPos_;
	inEndRotDir_.y = 0.0;
	inEndRotDir_.Normalize();

	// 回転する時価を求める
	float angle = Math::AngleBetweenRadians(inStartRotDir_, inEndRotDir_);
	if (angle > 0.0001f) {
		inRotateMaxTime_ = angle / rotateSpeed_;
	} else {
		inRotateMaxTime_ = 0.0001f;
	}

	// 最後
	outStartRotDir_ = inEndRotDir_;
	outEndRotDir_ = endPos_ * -1.0f;
	outEndRotDir_.y = 0.0f;
	outEndRotDir_.Normalize();

	// 回転する時価を求める
	angle = Math::AngleBetweenRadians(outStartRotDir_, outEndRotDir_);
	if (angle > 0.0001f) {
		outRotateMaxTime_ = angle / rotateSpeed_;
	} else {
		outRotateMaxTime_ = 0.0001f;
	}

	GetCommonData().animator->StartAnimation(BossAnimationType::kMove, "基本移動");
}

void ResetAction::Update() {

	switch (state_)
	{
	case ResetAction::State::kIn: {
		timer_ += FpsCounter::GetGameDeltaTime() / inRotateMaxTime_;

		// 回転
		Vector3 dir = Slerp(inStartRotDir_, inEndRotDir_, timer_);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

		if (timer_ >= 1.0f) {
			GetCommonData().transform.rotate.y = std::atan2f(inEndRotDir_.x, inEndRotDir_.z);
			timer_ = 0.0f;
			state_ = State::kMain;
		}
		break;
	}

	case ResetAction::State::kMain: {
		timer_ += FpsCounter::GetGameDeltaTime() / moveMaxTime_;

		// 移動
		GetCommonData().transform.translate = Lerp(startPos_, endPos_, timer_, EaseType::kEaseInOutQuad);

		if (timer_ >= 1.0f) {
			timer_ = 0.0f;
			state_ = State::kOut;
			GetCommonData().transform.translate = endPos_;
		}
		break;
	}

	case ResetAction::State::kOut: {
		timer_ += FpsCounter::GetGameDeltaTime() / outRotateMaxTime_;

		// 回転
		Vector3 dir = Slerp(outStartRotDir_, outEndRotDir_, timer_);
		// Y軸周りの角度
		GetCommonData().transform.rotate.y = std::atan2f(dir.x, dir.z);

		if (timer_ >= 1.0f) {
			GetCommonData().transform.translate = endPos_;
			SetFinished(true);
		}
		break;
	}
	}

}

void ResetAction::Exit() {
}

void ResetAction::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "ResetAction";
	int index = 0;

	param->Register("MoveSpeed", moveSpeed_, index++, subGroup);
	param->Register("RotateSpeed", rotateSpeed_, index++, subGroup);
	param->Register("ResetRadiusRatio", resetRadiusRatio_, index++, subGroup);
}
