#include "pch.h"
#include"FPSCounter.h"
#include"ImGuiManager.h"
#include <algorithm>
using namespace GameEngine;

float FpsCounter::deltaTime_ = FpsCounter::kFixedDeltaTime;
float FpsCounter::gameDeltaTime_ = FpsCounter::kFixedDeltaTime;
float FpsCounter::timeScale_ = 1.0f;
float FpsCounter::fps_ = FpsCounter::kTargetFps;
float FpsCounter::measuredDeltaTime_ = FpsCounter::kFixedDeltaTime;
int FpsCounter::frameCount_ = 0;

void FpsCounter::Initialize() {
	preTime_ = std::chrono::high_resolution_clock::now();
}

void FpsCounter::Update() {
	// デルタ時間は固定で1/60秒進める
	deltaTime_ = kFixedDeltaTime;

	// ゲーム用のデルタ時間はタイムスケールを反映して毎フレーム更新する
	gameDeltaTime_ = deltaTime_ * timeScale_;

	/// FPSの計測
	// 現在時刻を取得
	currentTime_ = std::chrono::high_resolution_clock::now();

	// 前のフレームとの経過時間を求める
	std::chrono::duration<float> delta = currentTime_ - preTime_;
	preTime_ = currentTime_;
	measuredDeltaTime_ = delta.count();

	// 秒数を累積
	elapsedTime_ += measuredDeltaTime_;
	frameCount_++;

	// 1秒ごとにFPSを更新
	if (elapsedTime_ >= 1.0f) {
		fps_ = static_cast<float>(frameCount_) / elapsedTime_;
		elapsedTime_ = 0.0f;
		frameCount_ = 0;
	}
}

void FpsCounter::SetTimeScale(float timeScale) {
	timeScale_ = std::max(timeScale, 0.0f);
	// このフレームの途中で設定された場合もすぐに反映する
	gameDeltaTime_ = deltaTime_ * timeScale_;
}
