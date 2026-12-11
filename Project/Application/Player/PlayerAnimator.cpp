#include "pch.h"
#include "PlayerAnimator.h"
#include <algorithm>
#include <cmath>
#include "FPSCounter.h"
#include "DebugParameter.h"
using namespace GameEngine;

PlayerAnimator::PlayerAnimator(GameEngine::Model* model, GameEngine::AnimationManager* animationManager) {

	// アニメーションデータを取得
	animationData_[PlayerAnimationType::kWalk] = animationManager->GetNameByAnimations("PlayerWalk");
	animationData_[PlayerAnimationType::kAirMove] = animationManager->GetNameByAnimations("PlayerAirMove");
	animationData_[PlayerAnimationType::kRushAttack] = animationManager->GetNameByAnimations("PlayerRush");
	animationData_[PlayerAnimationType::kDownAttack] = animationManager->GetNameByAnimations("PlayerDownAttack");


	// アニメーターを初期化
	animator_.Initialize(model, &animationData_[PlayerAnimationType::kWalk]["歩き"]);
	currentType_ = PlayerAnimationType::kWalk;
}

void PlayerAnimator::Initialize() {
	// 初期設定
	StartAnimation(PlayerAnimationType::kWalk, "歩き");

	currentType_ = PlayerAnimationType::kWalk;

	// 拡縮アニメーションをリセット
	scaleAnimType_ = PlayerScaleAnimationType::kNone;
	scaleAnimTimer_ = 0.0f;
	scaleAnimStrength_ = 1.0f;
	scale_ = { 1.0f,1.0f,1.0f };
}

void PlayerAnimator::Update() {
	// 拡縮アニメーションの更新
	UpdateScaleAnimation();

	if (isStop_) { return; }

	timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;

	if (timer_ >= 1.0f) {

		if (isLoop_) {
			timer_ = 0.0f;
		} else {
			timer_ = 1.0f;
		}
	}

	animator_.ComputeUpdate(timer_);
}

void PlayerAnimator::StartAnimation(PlayerAnimationType type, const std::string& animeName, bool isLoop) {
	isLoop_ = isLoop;
	maxTime_ = animationData_[type][animeName].duration;
	timer_ = 0.0f;
	currentType_ = type;
	// アニメーションデータをセット
	animator_.SetAnimationData(&animationData_[type][animeName]);
}

void PlayerAnimator::StartAnimation(PlayerAnimationType type, const std::string& animeName, float maxTime, bool isLoop) {
	isLoop_ = isLoop;
	maxTime_ = maxTime;
	timer_ = 0.0f;
	currentType_ = type;
	// アニメーションデータをセット
	animator_.SetAnimationData(&animationData_[type][animeName]);
}

void PlayerAnimator::RegisterParameter(GameEngine::DebugParameter* param) {
	std::string subGroup = "ScaleAnimation";
	int index = 0;
	param->Register("RushStretchAmount", rushStretchAmount_, index++, subGroup);
	param->Register("RushStretchDuration", rushStretchDuration_, index++, subGroup);
	param->Register("RushSquashAmount", rushSquashAmount_, index++, subGroup);
	param->Register("RushSquashDuration", rushSquashDuration_, index++, subGroup);
	param->Register("WobbleCount", scaleAnimWobbleCount_, index++, subGroup);
	param->Register("Level1Factor", scaleAnimLevel1Factor_, index++, subGroup);
	param->Register("Level2Factor", scaleAnimLevel2Factor_, index++, subGroup);
	param->Register("Level3Factor", scaleAnimLevel3Factor_, index++, subGroup);
	param->Register("FallStretchAmount", fallStretchAmount_, index++, subGroup);
	param->Register("FallStretchSpeed", fallStretchSpeed_, index++, subGroup);
	param->Register("LandSquashAmount", landSquashAmount_, index++, subGroup);
	param->Register("LandSquashDuration", landSquashDuration_, index++, subGroup);
}

void PlayerAnimator::StopScaleAnimation() {
	scaleAnimType_ = PlayerScaleAnimationType::kNone;
	scaleAnimTimer_ = 0.0f;
	scale_ = { 1.0f,1.0f,1.0f };
}

void PlayerAnimator::StartScaleAnimation(PlayerScaleAnimationType type, uint32_t level) {
	scaleAnimType_ = type;
	scaleAnimTimer_ = 0.0f;

	// 攻撃の強さに応じて拡縮の強さを変える
	switch (level) {
	case 2: scaleAnimStrength_ = scaleAnimLevel2Factor_; break;
	case 3: scaleAnimStrength_ = scaleAnimLevel3Factor_; break;
	default: scaleAnimStrength_ = scaleAnimLevel1Factor_; break;
	}
}

void PlayerAnimator::UpdateScaleAnimation() {
	if (scaleAnimType_ == PlayerScaleAnimationType::kNone) {
		scale_ = { 1.0f,1.0f,1.0f };
		return;
	}

	// 落下中は縦長の形に近づけて維持する
	if (scaleAnimType_ == PlayerScaleAnimationType::kFallStretch) {
		float amount = fallStretchAmount_ * scaleAnimStrength_;
		Vector3 target = { 1.0f - amount * 0.5f, 1.0f + amount, 1.0f - amount * 0.5f };
		float rate = 1.0f - std::expf(-fallStretchSpeed_ * FpsCounter::GetGameDeltaTime());
		scale_.x += (target.x - scale_.x) * rate;
		scale_.y += (target.y - scale_.y) * rate;
		scale_.z += (target.z - scale_.z) * rate;
		return;
	}

	// 種類に応じた強さと時間
	bool isStretch = (scaleAnimType_ == PlayerScaleAnimationType::kStretch);
	bool isLand = (scaleAnimType_ == PlayerScaleAnimationType::kLandSquash);
	float amount = 0.0f;
	float duration = 0.0f;
	if (isStretch) {
		amount = rushStretchAmount_;
		duration = rushStretchDuration_;
	} else if (isLand) {
		amount = landSquashAmount_;
		duration = landSquashDuration_;
	} else {
		amount = rushSquashAmount_;
		duration = rushSquashDuration_;
	}
	amount *= scaleAnimStrength_;

	scaleAnimTimer_ += FpsCounter::GetGameDeltaTime();
	float t = (duration > 0.0f) ? std::clamp(scaleAnimTimer_ / duration, 0.0f, 1.0f) : 1.0f;

	if (t >= 1.0f) {
		scaleAnimType_ = PlayerScaleAnimationType::kNone;
		scale_ = { 1.0f,1.0f,1.0f };
		return;
	}

	// 減衰しながら揺れるように
	constexpr float kPi = 3.14159265f;
	float decay = (1.0f - t) * (1.0f - t);
	// 着地は衝撃で潰れた状態から始めるためcos、それ以外は0から始まるsin
	float phase = t * kPi * scaleAnimWobbleCount_;
	float wave = (isLand ? std::cosf(phase) : std::sinf(phase)) * decay;

	// 拡縮変化
	float sign = isStretch ? 1.0f : -1.0f;
	float scaleY = 1.0f + sign * amount * wave;
	float scaleXZ = 1.0f - sign * amount * wave * 0.5f;

	scale_ = { scaleXZ, scaleY, scaleXZ };
}