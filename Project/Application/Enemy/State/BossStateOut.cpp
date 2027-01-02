#include "pch.h"
#include "BossStateOut.h"
#include "FpsCounter.h"
#include "EasingManager.h"
#include "AudioManager.h"
using namespace GameEngine;

namespace {
	// 撃破ムービーの開始位置
	constexpr Vector3 kDefeatStartPosition = { 0.0f,2.0f,0.0f };
	// 前後に揺れる速さ
	constexpr float kSwaySpeedRatioZ = 2.0f;
}

BossStateOut::BossStateOut(BossStateCommonData& commonData) : stateCommonData_(commonData) {

	std::string subGroup = "StateOutAnimation";
	int index = 0;
	stateCommonData_.debugParame->Register("InMaxTime", inMaxTime_, index++, subGroup);
	stateCommonData_.debugParame->Register("FadeMaxTime", fadeMaxTime_, index++, subGroup);
	stateCommonData_.debugParame->Register("StartPosY", startPosY_, index++, subGroup);
	stateCommonData_.debugParame->Register("EndPosY", endPosY_, index++, subGroup);
	stateCommonData_.debugParame->Register("SwaySpeed", swaySpeed_, index++, subGroup);
	stateCommonData_.debugParame->Register("SwayPhase", swayPhase_, index++, subGroup);
	stateCommonData_.debugParame->Register("SwayWeithX", swayWeithX_, index++, subGroup);
	stateCommonData_.debugParame->Register("SwayWeithZ", swayWeithZ_, index++, subGroup);
	stateCommonData_.debugParame->Register("CycleHeight", cycleHeight_, index++, subGroup);
	stateCommonData_.debugParame->Register("CycleCount", cycleCount_, index++, subGroup);

	// 音声取得
	bossDieSH_ = AudioManager::GetInstance().GetHandleByName("BossDie.mp3");
}

void BossStateOut::Enter() {
	// 画面が白で覆われてからムービーを開始するので、それまでは待機する
	phase_ = Phase::kWait;
	timer_ = 0.0f;
	stateCommonData_.isDefeatMovieEnd = false;

	// 死亡した音
	AudioManager::GetInstance().Play(bossDieSH_, 1.0f, false, "SE");
}

void BossStateOut::StartMovie() {
	// 初期位置
	stateCommonData_.worldTransform->transform_.translate = kDefeatStartPosition;
	stateCommonData_.worldTransform->transform_.rotate = { 0.0f,3.2f,0.0f };

	phase_ = Phase::kIn;
	timer_ = 0.0f;

	// 撃破のアニメーションに切り替える
	stateCommonData_.animator->StartAnimation(BossAnimationType::kDeath, "アーマチュア", false);
}

void BossStateOut::Update() {

	switch (phase_)
	{
	case BossStateOut::Phase::kWait:
		// 撃破ムービーの開始が要求されたら開始する
		if (stateCommonData_.isStartDefeatMovie) {
			stateCommonData_.isStartDefeatMovie = false;
			StartMovie();
		}
		break;

	case BossStateOut::Phase::kIn: {
		timer_ += FpsCounter::GetGameDeltaTime() / inMaxTime_;

		// 地面に近づくほど揺れ幅を小さくする
		float swayFade = 1.0f - timer_;

		// X軸とZ軸で周期の異なるsin波を使い、不規則に揺れながら落ちるようにする
		float timeValue = timer_ * swaySpeed_ + swayPhase_;
		float swayOffsetX = std::sinf(timeValue) * swayWeithX_ * swayFade;
		float swayOffsetZ = std::sinf(timeValue * kSwaySpeedRatioZ) * swayWeithZ_ * swayFade;

		Vector3 basePos;
		basePos.x = 0.0f;
		basePos.y = Lerp(startPosY_, endPosY_, timer_, EaseType::kEaseInOutQuad);
		basePos.z = 0.0f;

		// 縦移動
		float posY = 0.0f;
		float totalCycle = timer_ * cycleCount_;
		float localTimer = std::fmodf(totalCycle, 1.0f);

		// 1周期の前半で上昇、後半で下降させる
		if (localTimer <= 0.5f) {
			float t = localTimer / 0.5f;
			posY = Lerp(0.0f, cycleHeight_, t, EaseType::kEaseInOutQuad);
		} else {
			float t = (localTimer - 0.5f) / 0.5f;
			posY = Lerp(cycleHeight_, 0.0f, t, EaseType::kEaseInOutQuad);
		}

		basePos.y += posY;

		stateCommonData_.worldTransform->transform_.translate = basePos + Vector3(swayOffsetX, 0.0f, swayOffsetZ);

		if (timer_ >= 1.0f) {
			phase_ = Phase::kFade;
			timer_ = 0.0f;
		}
		break;
	}

	case BossStateOut::Phase::kFade: {

		timer_ += FpsCounter::GetGameDeltaTime() / fadeMaxTime_;

		if (timer_ >= 1.0f) {
			// ボスの全ての処理が終了したので撃破ムービーの終了を知らせる
			timer_ = 1.0f;
			stateCommonData_.isDefeatMovieEnd = true;
		}
		break;
	}
	}
}

void BossStateOut::Exit() {

}