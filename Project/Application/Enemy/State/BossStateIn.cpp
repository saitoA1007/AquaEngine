#include "pch.h"
#include "BossStateIn.h"
#include "EasingManager.h"
#include "FpsCounter.h"
#include "MyMath.h"
using namespace GameEngine;

namespace {
	// 登場時に回転する角度(4回転半)
	constexpr float kAppearRotateRad = 360.0f * 4.5f * Math::kDegToRad;
}

BossStateIn::BossStateIn(BossStateCommonData& commonData) : stateCommonData_(commonData) {

}

void BossStateIn::Enter() {
	// 初期位置
	stateCommonData_.worldTransform->transform_.translate = { 0.0f,0.0f,0.0f };
	stateCommonData_.worldTransform->transform_.rotate = { 0.0f,3.2f,0.0f };

	// アニメーション
	stateCommonData_.animator->StartAnimation(BossAnimationType::kAppearance, "Appearance_Animation_Rotate");

	// 初期化
	isMove_ = true;
	delayBreakEgg_ = true;
	timer_ = 0.0f;
	stateCommonData_.isScream = false;
}

void BossStateIn::Update() {

	if (!stateCommonData_.isBreakEgg) { return; }

	// 卵が割れる演出を見せるため、少し待ってから卵を消す
	if (delayBreakEgg_) {
		timer_ += FpsCounter::GetGameDeltaTime() / delayMaxTime_;

		if (timer_ >= 1.0f) {
			timer_ = 0.0f;
			delayBreakEgg_ = false;
			// 卵を描画しない
			stateCommonData_.isDrawEgg = false;
		}
	}

	if (delayBreakEgg_) { return; }

	if (isMove_) {
		timer_ += FpsCounter::GetGameDeltaTime() / maxInTime_;

		// 上昇
		float riseY = Lerp(0.0f, moveHeight_, timer_);
		stateCommonData_.worldTransform->transform_.translate = startPos_;
		stateCommonData_.worldTransform->transform_.translate.y = startPos_.y + riseY;

		// 回転
		stateCommonData_.worldTransform->transform_.rotate.y = Lerp(0.0f, kAppearRotateRad, timer_);

		if (timer_ >= 1.0f) {
			stateCommonData_.worldTransform->transform_.rotate.y = kAppearRotateRad;
			isMove_ = false;
			// 次フェーズへ向けてタイマーリセット
			timer_ = 0.0f;

			// 叫びモージョンに以降
			stateCommonData_.animator->StartAnimation(BossAnimationType::kScream, "Scream", maxWaitTime_, false);
			stateCommonData_.isScream = true;

		}
	} else {
		// 待機タイマー
		timer_ += FpsCounter::GetGameDeltaTime() / maxWaitTime_;

		if (timer_ >= 1.0f) {
			stateCommonData_.bossStateRequest = BossState::kBattle;

			// アニメーション遷移
			stateCommonData_.animator->StartAnimation(BossAnimationType::kMove, "基本移動");
		}
	}
}

void BossStateIn::Skip() {
	// 卵が割れる前、すでに戦闘へ移る時は何もしない
	if (!stateCommonData_.isBreakEgg || stateCommonData_.bossStateRequest) { return; }

	// 卵を描画しない
	delayBreakEgg_ = false;
	stateCommonData_.isDrawEgg = false;

	// 上昇、回転が終わった位置にする
	isMove_ = false;
	timer_ = 0.0f;
	stateCommonData_.worldTransform->transform_.translate = startPos_;
	stateCommonData_.worldTransform->transform_.translate.y = startPos_.y + moveHeight_;
	stateCommonData_.worldTransform->transform_.rotate.y = kAppearRotateRad;

	// 戦闘へ移る
	stateCommonData_.bossStateRequest = BossState::kBattle;
	stateCommonData_.animator->StartAnimation(BossAnimationType::kMove, "基本移動");
}

void BossStateIn::Exit() {



}